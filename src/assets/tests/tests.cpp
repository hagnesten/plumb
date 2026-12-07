#ifdef PLUMB_HARNESS

#include "assets/tests/tests.h"
#include "assets/model/model.h"
#include "assets/writers/writers.h"
#include "assets/decode/decode.h"
#include "assets/unity/unity.h"
#include "assets/source2/source2.h"
#include "assets/iostore/iostore.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t assets::assets_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"assets fail " ).add ( what ).add ( L"\n" );

	};

	base::list < sample_file > files;
	const char* config = "volume=11\nname=test\n";

	files.emplace ( ).path = "scripts/config.txt";

	for ( int32_t i = 0; config [ i ]; i++ )
		files [ 0 ].bytes.push ( static_cast < uint8_t > ( config [ i ] ) );

	files.emplace ( ).path = "sound/beep.wav";
	sample_wav ( 8000, files [ 1 ].bytes );
	files.emplace ( ).path = "models/cube.obj";
	sample_obj ( files [ 2 ].bytes );
	files.emplace ( ).path = "textures/test.tga";
	sample_tga ( 16, 16, files [ 3 ].bytes );
	files.emplace ( ).path = "textures/logo.dds";
	sample_dds ( files [ 4 ].bytes );
	files.emplace ( ).path = "root.txt";
	files [ 5 ].bytes = files [ 0 ].bytes;

	for ( int32_t format = 0; format < 3; format++ ) {

		base::list < uint8_t > data;
		base::list < uint8_t > store;
		asset_archive archive;
		const wchar_t* label = format == 0 ? L"vpk" : ( format == 1 ? L"pak" : L"iostore" );
		bool opened = false;

		if ( format == 1 ) {

			files [ 1 ].compress = true;
			files [ 3 ].compress = true;

		}

		if ( format == 2 ) {

			files [ 0 ].compress = false;
			files [ 1 ].compress = true;

		}

		if ( format == 0 )
			build_vpk ( files, data );
		else if ( format == 1 )
			build_pak ( files, data );
		else
			build_iostore ( files, data, store );

		opened = open_archive ( data.data ( ), static_cast < uint64_t > ( data.count ( ) ), label, archive );

		if ( format == 2 && opened ) {

			archive.parts.emplace ( ) = store;
			classify_entries ( archive );

		}

		verify ( opened && archive.entries.count ( ) == files.count ( ), base::writer ( ).add ( label ).add ( L" opens and lists every file" ).text ( ) );

		bool same = opened;

		for ( int32_t i = 0; same && i < archive.entries.count ( ); i++ ) {

			base::list < uint8_t > got;
			int32_t match = -1;

			for ( int32_t k = 0; k < files.count ( ); k++ ) {

				base::writer wide;

				for ( int32_t c = 0; files [ static_cast < size_t > ( k ) ].path [ c ]; c++ )
					wide.add ( static_cast < wchar_t > ( files [ static_cast < size_t > ( k ) ].path [ c ] ) );

				if ( format != 2 && base::compare_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), wide.text ( ) ) == 0 )
					match = k;

				if ( format == 2 && k == i )
					match = k;

			}

			same = match >= 0 && extract_asset ( archive, i, got ) && got.count ( ) >= files [ static_cast < size_t > ( match ) ].bytes.count ( );

			for ( int32_t b = 0; same && b < files [ static_cast < size_t > ( match ) ].bytes.count ( ); b++ )
				same = got [ static_cast < size_t > ( b ) ] == files [ static_cast < size_t > ( match ) ].bytes [ static_cast < size_t > ( b ) ];

		}

		verify ( same, base::writer ( ).add ( label ).add ( L" extracts every file byte for byte" ).text ( ) );

		if ( format != 2 ) {

			int32_t textures = 0;
			int32_t sounds = 0;
			int32_t meshes = 0;
			int32_t texts = 0;

			for ( const asset_entry& entry : archive.entries ) {

				textures += entry.kind == asset_kind::TEXTURE ? 1 : 0;
				sounds += entry.kind == asset_kind::SOUND ? 1 : 0;
				meshes += entry.kind == asset_kind::MESH ? 1 : 0;
				texts += entry.kind == asset_kind::TEXT ? 1 : 0;

			}

			verify ( textures == 2 && sounds == 1 && meshes == 1 && texts == 2, base::writer ( ).add ( label ).add ( L" sorts files into textures, sounds, meshes and text" ).text ( ) );

		} else {

			int32_t texts = 0;

			for ( const asset_entry& entry : archive.entries )
				texts += entry.kind == asset_kind::TEXT ? 1 : 0;

			verify ( texts >= 1, L"iostore chunks are sorted by their contents" );

		}

	}

	{

		base::list < uint8_t > text;
		base::list < uint8_t > texture;
		base::list < uint8_t > bundle;
		asset_archive archive;
		const char* script = "hello from a bundle";

		for ( int32_t i = 0; script [ i ]; i++ )
			text.push ( static_cast < uint8_t > ( script [ i ] ) );

		for ( int32_t i = 0; i < 20; i++ )
			texture.push ( static_cast < uint8_t > ( i + 1 ) );

		build_unity_bundle ( text, texture, bundle );

		bool opened = open_archive ( bundle.data ( ), static_cast < uint64_t > ( bundle.count ( ) ), L"test.bundle", archive );
		int32_t text_index = -1;
		int32_t texture_index = -1;

		for ( int32_t i = 0; opened && i < archive.entries.count ( ); i++ ) {

			text_index = archive.entries [ static_cast < size_t > ( i ) ].extra == static_cast < uint64_t > ( unity_class_text ) ? i : text_index;
			texture_index = archive.entries [ static_cast < size_t > ( i ) ].extra == static_cast < uint64_t > ( unity_class_texture ) ? i : texture_index;

		}

		verify ( opened && archive.format == archive_format::UNITY_BUNDLE && archive.entries.count ( ) == 4, L"a Unity bundle lists its nodes and objects" );

		base::list < uint8_t > got;

		verify ( text_index >= 0 && extract_asset ( archive, text_index, got ) && got.count ( ) == text.count ( ) && got [ 0 ] == 'h' && archive.entries [ static_cast < size_t > ( text_index ) ].kind == asset_kind::TEXT, L"a TextAsset is extracted as its text" );
		verify ( texture_index >= 0 && archive.entries [ static_cast < size_t > ( texture_index ) ].kind == asset_kind::TEXTURE && extract_asset ( archive, texture_index, got ) && got.count ( ) == 20 && got [ 19 ] == 20, L"a Texture2D object is extracted as raw bytes" );

		bool resource = false;

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			if ( assets::ends_with_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L".resS" ) && extract_asset ( archive, i, got ) && got.count ( ) == 14 && got [ 0 ] == 'R' )
				resource = true;

		}

		verify ( resource, L"a bundle's resource node is extracted" );

		const uint8_t block [ ] = { 0x41, 'a', 'b', 'c', 'd', 0x04, 0x00 };
		const uint8_t overlap [ ] = { 0x12, 'x', 0x01, 0x00 };
		uint8_t expanded [ 9 ];
		uint8_t out [ 7 ];

		verify ( lz4_block ( block, sizeof ( block ), expanded, 9 ) && expanded [ 3 ] == 'd' && expanded [ 8 ] == 'a', L"lz4 expands a back reference" );
		verify ( lz4_block ( overlap, sizeof ( overlap ), out, 7 ) && out [ 0 ] == 'x' && out [ 6 ] == 'x', L"lz4 expands an overlapping back reference" );

	}

	{

		loader::picture image;
		base::list < uint8_t > tga;
		base::list < uint8_t > dds;
		base::list < uint8_t > wav;
		base::list < uint8_t > obj;
		sound_info sound;
		base::list < line_segment > lines;
		int32_t vertices = 0;
		int32_t faces = 0;

		sample_tga ( 16, 16, tga );
		sample_dds ( dds );
		sample_wav ( 4000, wav );
		sample_obj ( obj );

		verify ( decode_asset_image ( tga.data ( ), static_cast < uint64_t > ( tga.count ( ) ), image ) && image.width == 16 && image.height == 16 && image.bgra [ 0 ] == 0 && image.bgra [ 2 ] == 128 && image.bgra [ 4 ] > 0, L"a TGA decodes with its pixels in place" );
		verify ( decode_asset_image ( dds.data ( ), static_cast < uint64_t > ( dds.count ( ) ), image ) && image.width == 8 && image.bgra [ 2 ] == 255 && image.bgra [ 0 ] == 0, L"a DXT1 texture decodes" );
		base::list < uint8_t > vtex;
		base::list < uint8_t > vtex_unknown;
		loader::picture texture;
		base::text problem;

		sample_vtex ( 1, vtex );
		sample_vtex ( 98, vtex_unknown );

		verify ( decode_vtex ( vtex.data ( ), static_cast < uint64_t > ( vtex.count ( ) ), texture, problem ) && texture.width == 8 && texture.bgra [ 2 ] == 255 && texture.bgra [ 0 ] == 0, L"a Source 2 texture decodes" );
		verify ( !decode_vtex ( vtex_unknown.data ( ), static_cast < uint64_t > ( vtex_unknown.count ( ) ), texture, problem ) && !problem.empty ( ), L"an undecoded Source 2 texture format says so" );
		verify ( read_wav ( wav.data ( ), static_cast < uint64_t > ( wav.count ( ) ), sound ) && sound.channels == 1 && sound.rate == 22050 && sound.frames == 4000 && sound.peaks [ preview_peaks - 1 ] > sound.peaks [ 2 ], L"a WAV gives its format and a waveform" );
		verify ( mesh_wireframe ( obj.data ( ), static_cast < uint64_t > ( obj.count ( ) ), lines, vertices, faces ) && vertices == 8 && faces == 6 && lines.count ( ) == 24, L"an OBJ gives a wireframe" );

	}

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"assets: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = line.size ( ) < room - 1 ? line.size ( ) : room - 1;

	for ( int32_t i = 0; i < length; i++ )
		report [ i ] = line.text ( ) [ i ];

	report [ length ] = 0;

	return failed;

}

#endif