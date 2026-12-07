#ifdef PLUMB_HARNESS

#include "host/assets_test/assets_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "assets/model/model.h"
#include "assets/writers/writers.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool host::assets_test_mode ( ) {

	const wchar_t* target = argument ( L"--assets-test" );
	const wchar_t* folder = argument ( L"--assets-folder" );

	if ( !target || !folder )
		return false;

	base::list < char > out;
	int32_t failures = 0;
	debugger::snapshot none;
	base::list < assets::sample_file > files;
	const char* config = "volume=11\nname=test\nfullscreen=0\n";

	files.emplace ( ).path = "scripts/config.txt";

	for ( int32_t i = 0; config [ i ]; i++ )
		files [ 0 ].bytes.push ( static_cast < uint8_t > ( config [ i ] ) );

	files.emplace ( ).path = "sound/beep.wav";
	assets::sample_wav ( 8000, files [ 1 ].bytes );
	files.emplace ( ).path = "models/cube.obj";
	assets::sample_obj ( files [ 2 ].bytes );
	files.emplace ( ).path = "textures/gradient.tga";
	assets::sample_tga ( 32, 32, files [ 3 ].bytes );
	files.emplace ( ).path = "textures/logo.dds";
	assets::sample_dds ( files [ 4 ].bytes );
	files [ 1 ].compress = true;
	files [ 3 ].compress = true;

	base::list < uint8_t > vpk;
	base::list < uint8_t > pak;
	base::list < uint8_t > table;
	base::list < uint8_t > store;
	base::list < uint8_t > bundle;
	base::list < uint8_t > bundle_text;
	base::list < uint8_t > bundle_texture;
	const char* script = "print('loaded from a Unity bundle')\n";

	for ( int32_t i = 0; script [ i ]; i++ )
		bundle_text.push ( static_cast < uint8_t > ( script [ i ] ) );

	for ( int32_t i = 0; i < 20; i++ )
		bundle_texture.push ( static_cast < uint8_t > ( i * 9 ) );

	assets::build_vpk ( files, vpk );
	assets::build_pak ( files, pak );
	assets::build_iostore ( files, table, store );
	assets::build_unity_bundle ( bundle_text, bundle_texture, bundle );

	const wchar_t* names [ 5 ] = { L"sample_dir.vpk", L"sample.pak", L"sample.utoc", L"sample.ucas", L"sample.bundle" };
	const base::list < uint8_t >* contents [ 5 ] = { &vpk, &pak, &table, &store, &bundle };

	for ( int32_t i = 0; i < 5; i++ ) {

		base::writer path;

		path.add ( folder ).add ( L"\\" ).add ( names [ i ] );
		remote_report ( out, base::writer ( ).add ( L"wrote " ).add ( names [ i ] ).text ( ), none, failures, files::write ( path.text ( ), reinterpret_cast < const char* > ( contents [ i ]->data ( ) ), contents [ i ]->count ( ) ) );

	}

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( i == 3 )
			continue;

		base::writer path;
		base::list < char > bytes;
		assets::asset_archive archive;

		path.add ( folder ).add ( L"\\" ).add ( names [ i ] );

		bool read = files::read ( path.text ( ), bytes );
		bool opened = read && assets::open_archive ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) - 1 ), names [ i ], archive );

		if ( opened && archive.format == assets::archive_format::IOSTORE ) {

			base::list < char > extra;
			base::writer second;

			second.add ( folder ).add ( L"\\sample.ucas" );
			files::read ( second.text ( ), extra );

			base::list < uint8_t >& part = archive.parts.emplace ( );

			for ( int32_t k = 0; k + 1 < extra.count ( ); k++ )
				part.push ( static_cast < uint8_t > ( extra [ static_cast < size_t > ( k ) ] ) );

			assets::classify_entries ( archive );

		}

		int32_t good = 0;

		for ( int32_t k = 0; opened && k < archive.entries.count ( ); k++ ) {

			base::list < uint8_t > got;

			good += assets::extract_asset ( archive, k, got ) && !got.empty ( ) ? 1 : 0;

		}

		append ( out, base::writer ( ).add ( names [ i ] ).add ( L": " ).add ( opened ? assets::format_name ( archive.format ) : L"not opened" ).add ( L", " ).number ( archive.entries.count ( ) ).add ( L" entries, " ).number ( good ).add ( L" extracted" ) );
		remote_report ( out, base::writer ( ).add ( names [ i ] ).add ( L" opens from disk and every entry extracts" ).text ( ), none, failures, opened && good == archive.entries.count ( ) && good >= 2 );

	}

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif