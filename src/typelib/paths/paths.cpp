#include "typelib/paths/paths.h"

bool typelib::separator_char ( wchar_t c ) {

	return c == L'/' || c == L'\\';

}

bool typelib::absolute_path ( const wchar_t* path ) {

	if ( !path || !path [ 0 ] )
		return false;

	if ( separator_char ( path [ 0 ] ) )
		return true;

	return path [ 1 ] == L':' && ( ( path [ 0 ] >= L'a' && path [ 0 ] <= L'z' ) || ( path [ 0 ] >= L'A' && path [ 0 ] <= L'Z' ) );

}

void typelib::folder_of ( const wchar_t* path, base::text& out ) {

	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ ) {

		if ( separator_char ( path [ i ] ) )
			cut = i;

	}

	base::list < wchar_t > folder;

	for ( int32_t i = 0; i < cut; i++ )
		folder.push ( path [ i ] );

	if ( cut == 0 )
		folder.push ( path [ 0 ] );

	if ( cut < 0 )
		folder.push ( L'.' );

	folder.push ( 0 );
	out.set ( folder.data ( ) );

}

void typelib::join_path ( const wchar_t* folder, const char* name, int32_t length, base::list < wchar_t >& out ) {

	out.clear ( );

	base::list < wchar_t > wide;

	widen ( name, length, wide );

	if ( absolute_path ( wide.data ( ) ) ) {

		out = wide;

		return;

	}

	join_wide ( folder, wide.data ( ), out );

}

void typelib::join_wide ( const wchar_t* folder, const wchar_t* name, base::list < wchar_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; folder && folder [ i ]; i++ )
		out.push ( folder [ i ] );

	if ( !out.empty ( ) && !separator_char ( out.back ( ) ) )
		out.push ( L'/' );

	for ( int32_t i = 0; name [ i ]; i++ )
		out.push ( name [ i ] );

	out.push ( 0 );

}

void typelib::path_key ( const wchar_t* path, base::list < char >& out ) {

	out.clear ( );

	base::list < int32_t > starts;
	int32_t at = 0;

	while ( path [ at ] ) {

		int32_t begin = at;

		while ( path [ at ] && !separator_char ( path [ at ] ) )
			at++;

		int32_t length = at - begin;

		if ( path [ at ] )
			at++;

		if ( length == 0 && begin > 0 )
			continue;

		if ( length == 1 && path [ begin ] == L'.' )
			continue;

		if ( length == 2 && path [ begin ] == L'.' && path [ begin + 1 ] == L'.' && !starts.empty ( ) ) {

			out.resize ( static_cast < size_t > ( starts.back ( ) ) );
			starts.pop ( );

			continue;

		}

		starts.push ( out.count ( ) );

		if ( !out.empty ( ) || begin > 0 )
			out.push ( '/' );

		for ( int32_t i = begin; i < begin + length; i++ ) {

			wchar_t c = path [ i ];

#if defined ( _WIN32 )
			if ( c >= L'A' && c <= L'Z' )
				c = static_cast < wchar_t > ( c + 32 );
#endif

			if ( c < 128 )
				out.push ( static_cast < char > ( c ) );
			else {

				const char* digits = "0123456789abcdef";

				out.push ( '%' );

				for ( int32_t shift = 12; shift >= 0; shift -= 4 )
					out.push ( digits [ ( c >> shift ) & 15 ] );

			}

		}

	}

}

void typelib::widen ( const char* text, int32_t length, base::list < wchar_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( text [ i ] ) ) );

	out.push ( 0 );

}

void typelib::narrow ( const wchar_t* text, base::list < char >& out ) {

	out.clear ( );

	for ( int32_t i = 0; text && text [ i ]; i++ )
		out.push ( text [ i ] < 128 ? static_cast < char > ( text [ i ] ) : '?' );

	out.push ( 0 );

}
