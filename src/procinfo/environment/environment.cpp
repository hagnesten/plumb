#include "procinfo/environment/environment.h"
#include "procinfo/native/native.h"

void procinfo::split_block ( const wchar_t* block, int32_t length, base::list < base::text >& out ) {

	out.clear ( );

	int32_t start = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( block [ i ] )
			continue;

		if ( i == start )
			break;

		base::list < wchar_t > item;

		for ( int32_t k = start; k < i; k++ )
			item.push ( block [ k ] );

		item.push ( 0 );
		out.emplace ( ).set ( item.data ( ) );
		start = i + 1;

	}

}

#if defined ( _WIN32 )

#include <windows.h>

bool procinfo::read_environment ( uint32_t id, environment_info& out ) {

	out = environment_info ( );

	if ( !load_native ( ) || !native.query_process )
		return false;

	void* process = open_target ( id, false );

	if ( !process )
		return false;

	bool wow = process_bits ( id ) == 32;
	uint64_t parameters = 0;
	bool ok = false;

	if ( wow ) {

		uint64_t peb32 = 0;

		if ( native.query_process ( process, 26, &peb32, 8, nullptr ) >= 0 && peb32 ) {

			uint32_t pointer = 0;

			if ( read_target ( process, peb32 + 0x10, &pointer, 4 ) )
				parameters = pointer;

		}

		if ( parameters ) {

			uint8_t block [ 0x298 ] = { };

			if ( read_target ( process, parameters, block, sizeof ( block ) ) ) {

				auto unicode = [ & ] ( uint32_t at, base::text& text ) {

					uint16_t length = 0;
					uint32_t buffer = 0;

					__builtin_memcpy ( &length, block + at, 2 );
					__builtin_memcpy ( &buffer, block + at + 4, 4 );
					read_unicode ( process, buffer, length, text );

				};

				uint32_t environment = 0;
				uint32_t environment_size = 0;

				unicode ( 0x24, out.folder );
				unicode ( 0x38, out.image );
				unicode ( 0x40, out.command );
				__builtin_memcpy ( &environment, block + 0x48, 4 );
				__builtin_memcpy ( &environment_size, block + 0x290, 4 );

				if ( environment ) {

					uint32_t size = environment_size && environment_size < ( 1u << 20 ) ? environment_size : 0x8000;
					base::list < wchar_t > text;

					text.resize ( size / 2 + 2 );

					bool got = read_target ( process, environment, text.data ( ), size );

					while ( !got && size > 0x1000 ) {

						size /= 2;
						got = read_target ( process, environment, text.data ( ), size );

					}

					if ( got ) {

						text [ size / 2 ] = 0;
						text [ size / 2 + 1 ] = 0;
						split_block ( text.data ( ), static_cast < int32_t > ( size / 2 + 2 ), out.variables );

					}

				}

				ok = true;

			}

		}

	} else {

		uint8_t basic [ 0x30 ] = { };
		uint64_t peb = 0;

		if ( native.query_process ( process, 0, basic, sizeof ( basic ), nullptr ) >= 0 )
			__builtin_memcpy ( &peb, basic + 8, 8 );

		if ( peb )
			read_target ( process, peb + 0x20, &parameters, 8 );

		if ( parameters ) {

			uint8_t block [ 0x400 ] = { };

			if ( read_target ( process, parameters, block, sizeof ( block ) ) ) {

				auto unicode = [ & ] ( uint32_t at, base::text& text ) {

					uint16_t length = 0;
					uint64_t buffer = 0;

					__builtin_memcpy ( &length, block + at, 2 );
					__builtin_memcpy ( &buffer, block + at + 8, 8 );
					read_unicode ( process, buffer, length, text );

				};

				uint64_t environment = 0;
				uint64_t environment_size = 0;

				unicode ( 0x38, out.folder );
				unicode ( 0x60, out.image );
				unicode ( 0x70, out.command );
				__builtin_memcpy ( &environment, block + 0x80, 8 );
				__builtin_memcpy ( &environment_size, block + 0x3F0, 8 );

				if ( environment ) {

					uint64_t size = environment_size && environment_size < ( 1u << 20 ) ? environment_size : 0x8000;
					base::list < wchar_t > text;

					text.resize ( static_cast < size_t > ( size / 2 + 2 ) );

					bool got = read_target ( process, environment, text.data ( ), static_cast < size_t > ( size ) );

					while ( !got && size > 0x1000 ) {

						size /= 2;
						got = read_target ( process, environment, text.data ( ), static_cast < size_t > ( size ) );

					}

					if ( got ) {

						text [ static_cast < size_t > ( size / 2 ) ] = 0;
						text [ static_cast < size_t > ( size / 2 + 1 ) ] = 0;
						split_block ( text.data ( ), static_cast < int32_t > ( size / 2 + 2 ), out.variables );

					}

				}

				ok = true;

			}

		}

	}

	close_target ( process );

	return ok;

}

#elif defined ( __linux__ )

bool procinfo::read_environment ( uint32_t id, environment_info& out ) {

	out = environment_info ( );

	char path [ 64 ];
	base::list < char > data;

	proc_path ( id, "exe", path, 64 );
	read_link ( path, out.image );
	proc_path ( id, "cwd", path, 64 );
	read_link ( path, out.folder );
	proc_path ( id, "cmdline", path, 64 );

	if ( read_file ( path, data ) ) {

		base::list < wchar_t > line;

		for ( int32_t i = 0; i + 1 < data.count ( ); i++ )
			line.push ( data [ static_cast < size_t > ( i ) ] ? static_cast < wchar_t > ( static_cast < uint8_t > ( data [ static_cast < size_t > ( i ) ] ) ) : L' ' );

		while ( !line.empty ( ) && line.back ( ) == L' ' )
			line.pop ( );

		line.push ( 0 );
		out.command.set ( line.data ( ) );

	}

	proc_path ( id, "environ", path, 64 );

	if ( !read_file ( path, data ) )
		return !out.image.empty ( );

	base::list < wchar_t > wide;

	for ( char c : data )
		wide.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( c ) ) );

	wide.push ( 0 );
	split_block ( wide.data ( ), wide.count ( ), out.variables );

	return true;

}

#endif
