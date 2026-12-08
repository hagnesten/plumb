#include "plugins/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"

const wchar_t* const disk::game_roots [ game_root_count ] = { L"particles", L"models", L"materials", L"maps", L"weapons", L"characters", L"agents", L"animation" };

const wchar_t* disk::game_path_start ( const wchar_t* path ) {

	const wchar_t* earliest = nullptr;

	for ( int32_t r = 0; r < game_root_count; r++ ) {

		int32_t length = base::text_length ( game_roots [ r ] );
		const wchar_t* found = nullptr;

		for ( const wchar_t* at = path; *at; at++ )
			if ( ( at == path || at [ -1 ] == L'\\' || at [ -1 ] == L'/' ) && base::starts_with ( at, base::text_length ( at ), game_roots [ r ] ) && ( at [ length ] == L'\\' || at [ length ] == L'/' ) )
				found = at;

		if ( found && ( !earliest || found < earliest ) )
			earliest = found;

	}

	return earliest;

}

void disk::native_path ( const wchar_t* path, base::writer& out ) {

	wchar_t separator = platform::path_separator ( );

	for ( const wchar_t* at = path; at && *at; at++ )
		out.add ( *at == L'/' || *at == L'\\' ? separator : *at );

}

bool disk::make_folders ( const wchar_t* path ) {

	base::writer partial;
	wchar_t separator = platform::path_separator ( );

	for ( const wchar_t* at = path; *at; at++ ) {

		if ( ( *at == L'\\' || *at == L'/' ) && partial.size ( ) > 2 && !platform::is_folder ( partial.text ( ) ) )
			platform::make_folder ( partial.text ( ) );

		partial.add ( *at == L'/' || *at == L'\\' ? separator : *at );

	}

	return true;

}

bool disk::write_bytes ( const wchar_t* path, const base::list < uint8_t >& bytes ) {

	base::writer native;

	native_path ( path, native );
	make_folders ( native.text ( ) );

	int64_t handle = platform::open_write ( native.text ( ) );

	if ( handle == platform::no_file )
		return false;

	bool ok = platform::write ( handle, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) == static_cast < int64_t > ( bytes.count ( ) );

	platform::close ( handle );

	return ok;

}

bool disk::read_bytes_from_disk ( const wchar_t* path, base::list < uint8_t >& out ) {

	out.clear ( );

	base::writer native;

	native_path ( path, native );

	int64_t handle = platform::open_read ( native.text ( ) );

	if ( handle == platform::no_file )
		return false;

	int64_t size = platform::file_size ( handle );

	if ( size < 0 || size > ( 1ll << 30 ) ) {

		platform::close ( handle );

		return false;

	}

	out.resize_raw ( static_cast < size_t > ( size ) );

	bool ok = platform::read ( handle, out.data ( ), static_cast < uint64_t > ( size ) ) == size;

	platform::close ( handle );

	return ok;

}