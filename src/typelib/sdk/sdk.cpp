#include "typelib/sdk/sdk.h"
#include "typelib/paths/paths.h"
#include "platform/files/files.h"

bool typelib::newest_folder ( const wchar_t* parent, base::list < wchar_t >& out, bool versions ) {

	base::list < platform::folder_entry > entries;

	if ( !platform::list_folder ( parent, entries ) )
		return false;

	auto newer = [ ] ( const wchar_t* a, const wchar_t* b ) {

		while ( *a || *b ) {

			uint64_t left = 0;
			uint64_t right = 0;

			while ( *a >= L'0' && *a <= L'9' )
				left = left * 10 + static_cast < uint64_t > ( *a++ - L'0' );

			while ( *b >= L'0' && *b <= L'9' )
				right = right * 10 + static_cast < uint64_t > ( *b++ - L'0' );

			if ( left != right )
				return left > right;

			if ( *a != *b )
				return *a > *b;

			if ( *a ) {

				a++;
				b++;

			}

		}

		return false;

	};

	const wchar_t* best = nullptr;

	for ( const platform::folder_entry& entry : entries ) {

		const wchar_t* name = entry.name.get ( );

		if ( !entry.folder || name [ 0 ] == L'.' )
			continue;

		if ( versions && !( name [ 0 ] >= L'0' && name [ 0 ] <= L'9' ) )
			continue;

		if ( !best || newer ( name, best ) )
			best = name;

	}

	if ( !best )
		return false;

	join_wide ( parent, best, out );

	return true;

}

int32_t typelib::windows_sdk_includes ( base::list < base::text >& out ) {

	int32_t added = 0;
	base::list < wchar_t > joined;

	auto add = [ & ] ( const wchar_t* folder ) {

		if ( !platform::is_folder ( folder ) )
			return;

		out.emplace ( ).set ( folder );
		added++;

	};

	const wchar_t* studios [ ] = { L"C:\\Program Files\\Microsoft Visual Studio\\2022\\Community", L"C:\\Program Files\\Microsoft Visual Studio\\2022\\Professional", L"C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise", L"C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools", L"C:\\Program Files\\Microsoft Visual Studio\\18\\Community" };

	for ( const wchar_t* studio : studios ) {

		base::list < wchar_t > tools;
		base::list < wchar_t > newest;

		join_wide ( studio, L"VC\\Tools\\MSVC", tools );

		if ( !newest_folder ( tools.data ( ), newest, true ) )
			continue;

		join_wide ( newest.data ( ), L"include", joined );
		add ( joined.data ( ) );

		break;

	}

	base::list < wchar_t > kit;

	if ( newest_folder ( L"C:\\Program Files (x86)\\Windows Kits\\10\\Include", kit, true ) ) {

		const wchar_t* parts [ ] = { L"ucrt", L"um", L"shared" };

		for ( const wchar_t* part : parts ) {

			join_wide ( kit.data ( ), part, joined );
			add ( joined.data ( ) );

		}

	}

	return added;

}

void typelib::linux_includes ( const wchar_t* root, base::list < base::text >& out, const char* triplet ) {

	base::list < wchar_t > joined;
	base::list < wchar_t > gcc;
	base::list < wchar_t > newest;
	wchar_t name [ 64 ] = { };
	wchar_t path [ 96 ] = { };

	for ( int32_t i = 0; triplet [ i ] && i < 63; i++ )
		name [ i ] = static_cast < wchar_t > ( triplet [ i ] );

	auto add = [ & ] ( const wchar_t* folder ) {

		if ( platform::is_folder ( folder ) )
			out.emplace ( ).set ( folder );

	};

	auto make = [ & ] ( const wchar_t* head, const wchar_t* tail ) {

		int32_t n = 0;

		for ( const wchar_t* at = head; *at && n < 95; at++ )
			path [ n++ ] = *at;

		for ( const wchar_t* at = name; *at && n < 95; at++ )
			path [ n++ ] = *at;

		for ( const wchar_t* at = tail; *at && n < 95; at++ )
			path [ n++ ] = *at;

		path [ n ] = 0;

		return path;

	};

	const wchar_t* compilers [ 2 ] = { L"usr/lib/gcc/", L"usr/lib/gcc-cross/" };

	for ( const wchar_t* compiler : compilers ) {

		join_wide ( root, make ( compiler, L"" ), gcc );

		if ( newest_folder ( gcc.data ( ), newest, true ) ) {

			join_wide ( newest.data ( ), L"include", joined );
			add ( joined.data ( ) );

			break;

		}

	}

	join_wide ( root, L"usr/local/include", joined );
	add ( joined.data ( ) );
	join_wide ( root, make ( L"usr/include/", L"" ), joined );
	add ( joined.data ( ) );
	join_wide ( root, L"usr/include", joined );
	add ( joined.data ( ) );
	join_wide ( root, make ( L"usr/", L"/include" ), joined );
	add ( joined.data ( ) );

}