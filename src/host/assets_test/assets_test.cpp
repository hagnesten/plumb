#ifdef PLUMB_HARNESS

#include "host/assets_test/assets_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "assets/model/model.h"
#include "assets/writers/writers.h"
#include "assets/kv3/kv3.h"
#include "assets/meshopt/meshopt.h"
#include "assets/source2/source2.h"
#include "assets/vmdl/vmdl.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool host::assets_test_mode ( ) {

	const wchar_t* probe = argument ( L"--assets-probe" );
	const wchar_t* match = argument ( L"--assets-match" );
	const wchar_t* probe_out = argument ( L"--assets-out" );

	const wchar_t* model = argument ( L"--vmdl-dump" );
	const wchar_t* model_out = argument ( L"--vmdl-out" );

	if ( model && model_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::model_mesh loaded;
		base::text problem;

		files::read_limited ( model, raw, 1ll << 30 );

		bool ok = raw.count ( ) > 1 && assets::load_vmdl ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), static_cast < uint64_t > ( raw.count ( ) - 1 ), loaded, problem );

		append ( report, base::writer ( ).add ( ok ? L"ok " : L"FAIL " ).add ( problem.get ( ) ).add ( L" mesh " ).add ( loaded.name.get ( ) ).add ( L" vertices " ).number ( loaded.vertices.count ( ) ).add ( L" indices " ).number ( loaded.indices.count ( ) ).add ( L" parts " ).number ( loaded.parts.count ( ) ) );
		append ( report, base::writer ( ).add ( L"bounds " ).fixed ( loaded.low [ 0 ], 2 ).add ( L" " ).fixed ( loaded.low [ 1 ], 2 ).add ( L" " ).fixed ( loaded.low [ 2 ], 2 ).add ( L" to " ).fixed ( loaded.high [ 0 ], 2 ).add ( L" " ).fixed ( loaded.high [ 1 ], 2 ).add ( L" " ).fixed ( loaded.high [ 2 ], 2 ) );

		for ( const assets::model_part& part : loaded.parts )
			append ( report, base::writer ( ).add ( L"part " ).number ( part.first_index ).add ( L" +" ).number ( part.index_count ).add ( L" " ).add ( part.material.get ( ) ) );

		for ( int32_t v = 0; v < loaded.vertices.count ( ) && v < 4; v++ )
			append ( report, base::writer ( ).add ( L"uv " ).fixed ( loaded.vertices [ static_cast < size_t > ( v ) ].uv [ 0 ], 4 ).add ( L" " ).fixed ( loaded.vertices [ static_cast < size_t > ( v ) ].uv [ 1 ], 4 ) );

		write_text ( model_out, report );

		return true;

	}

	const wchar_t* texture = argument ( L"--vtex-dump" );
	const wchar_t* texture_out = argument ( L"--vtex-out" );

	if ( texture && texture_out ) {

		base::list < char > raw;
		base::list < char > report;
		base::list < uint8_t > level;
		assets::vtex_info info;
		base::text problem;

		files::read_limited ( texture, raw, 1ll << 30 );

		bool ok = raw.count ( ) > 1 && assets::vtex_top_level ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), static_cast < uint64_t > ( raw.count ( ) - 1 ), info, level, problem );

		append ( report, base::writer ( ).add ( ok ? L"ok " : L"FAIL " ).add ( problem.get ( ) ).add ( L" " ).number ( info.width ).add ( L"x" ).number ( info.height ).add ( L" format " ).number ( info.format ).add ( L" mips " ).number ( info.mips ).add ( L" compressed " ).number ( info.compressed ? 1 : 0 ).add ( L" sizes " ).number ( info.packed_sizes.count ( ) ).add ( L" data at " ).number ( static_cast < int64_t > ( info.data_at ) ).add ( L" level bytes " ).number ( level.count ( ) ) );
		write_text ( texture_out, report );

		return true;

	}

	const wchar_t* mesh = argument ( L"--mesh-dump" );
	const wchar_t* mesh_out = argument ( L"--mesh-out" );

	if ( mesh && mesh_out ) {

		base::list < char > raw;
		base::list < char > report;
		base::list < uint8_t > vertices;
		base::list < uint32_t > indices;
		uint64_t vb_at = number_argument ( L"--vb-at", 0 );
		uint64_t vb_size = number_argument ( L"--vb-size", 0 );
		int32_t vb_count = static_cast < int32_t > ( number_argument ( L"--vb-count", 0 ) );
		int32_t vb_stride = static_cast < int32_t > ( number_argument ( L"--vb-stride", 0 ) );
		uint64_t ib_at = number_argument ( L"--ib-at", 0 );
		uint64_t ib_size = number_argument ( L"--ib-size", 0 );
		int32_t ib_count = static_cast < int32_t > ( number_argument ( L"--ib-count", 0 ) );

		files::read_limited ( mesh, raw, 1ll << 30 );

		const uint8_t* data = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		bool vertices_ok = vb_at + vb_size < static_cast < uint64_t > ( raw.count ( ) ) && assets::decode_vertices ( data + vb_at, vb_size, vb_count, vb_stride, vertices );
		bool indices_ok = ib_at + ib_size < static_cast < uint64_t > ( raw.count ( ) ) && assets::decode_indices ( data + ib_at, ib_size, ib_count, indices );
		uint32_t highest = 0;

		for ( uint32_t index : indices )
			highest = index > highest ? index : highest;

		append ( report, base::writer ( ).add ( L"vertices " ).add ( vertices_ok ? L"ok " : L"FAIL " ).number ( vertices.count ( ) / ( vb_stride > 0 ? vb_stride : 1 ) ).add ( L" indices " ).add ( indices_ok ? L"ok " : L"FAIL " ).number ( indices.count ( ) ).add ( L" highest index " ).number ( static_cast < int64_t > ( highest ) ) );

		base::list < char > obj;

		for ( int32_t v = 0; vertices_ok && v < vb_count; v++ ) {

			float position [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t bits = assets::read_u32 ( vertices.data ( ) + static_cast < size_t > ( v ) * vb_stride + k * 4 );

				for ( int32_t b = 0; b < 4; b++ )
					reinterpret_cast < uint8_t* > ( &position [ k ] ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

			}

			base::writer line;

			line.add ( L"v " ).fixed ( position [ 0 ], 4 ).add ( L" " ).fixed ( position [ 2 ], 4 ).add ( L" " ).fixed ( position [ 1 ], 4 );

			for ( const wchar_t* at = line.text ( ); *at; at++ )
				obj.push ( *at == 0x2212 ? '-' : static_cast < char > ( *at ) );

			obj.push ( '\n' );

			if ( v < 3 )
				append ( report, line );

		}

		for ( int32_t i = 0; indices_ok && i + 2 < indices.count ( ); i += 3 ) {

			base::writer line;

			line.add ( L"f " ).number ( indices [ static_cast < size_t > ( i ) ] + 1 ).add ( L" " ).number ( indices [ static_cast < size_t > ( i + 1 ) ] + 1 ).add ( L" " ).number ( indices [ static_cast < size_t > ( i + 2 ) ] + 1 );
			append ( obj, line );

		}

		base::writer obj_path;

		obj_path.add ( mesh_out ).add ( L".obj" );

		files::write ( obj_path.text ( ), obj.data ( ), obj.count ( ) );
		write_text ( mesh_out, report );

		return true;

	}

	const wchar_t* dump = argument ( L"--kv3-dump" );
	const wchar_t* dump_out = argument ( L"--kv3-out" );

	if ( dump && dump_out ) {

		base::list < char > raw;
		base::list < char > report;
		uint64_t wanted_offset = number_argument ( L"--kv3-at", 0 );

		files::read_limited ( dump, raw, 1ll << 30 );

		const uint8_t* data = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t size = static_cast < uint64_t > ( raw.count ( ) > 0 ? raw.count ( ) - 1 : 0 );
		assets::kv3_document document;
		bool ok = wanted_offset < size && assets::parse_kv3 ( data + wanted_offset, size - wanted_offset, document );
		base::list < wchar_t > tree;

		append ( report, base::writer ( ).add ( ok ? L"ok" : L"FAIL" ).add ( L" strings " ).number ( document.strings.count ( ) ).add ( L" nodes " ).number ( document.nodes.count ( ) ) );

		if ( !document.nodes.empty ( ) )
			assets::format_kv3 ( document, 0, 0, tree, 400000 );

		for ( wchar_t c : tree )
			report.push ( static_cast < char > ( c < 128 ? c : '?' ) );

		write_text ( dump_out, report );

		return true;

	}

	if ( probe && probe_out ) {

		base::list < char > report;
		platform::mapping map;
		assets::asset_archive archive;
		const wchar_t* extract = argument ( L"--assets-extract" );

		if ( !platform::map_file ( probe, false, map ) || !assets::open_archive_view ( map.data, map.size, L"probe", archive ) ) {

			append ( report, base::writer ( ).add ( L"FAIL open" ) );
			write_text ( probe_out, report );

			return true;

		}

		int32_t length = base::text_length ( probe );

		for ( int32_t part = 0; part < 1000 && assets::ends_with_folded ( probe, L"_dir.vpk" ); part++ ) {

			base::writer sibling;
			platform::mapping part_map;
			assets::data_view& view = archive.part_views.emplace ( );

			for ( int32_t i = 0; i < length - 8; i++ )
				sibling.add ( probe [ i ] );

			sibling.add ( L"_" ).add ( part < 100 ? L"0" : L"" ).add ( part < 10 ? L"0" : L"" ).number ( part ).add ( L".vpk" );

			if ( platform::exists ( sibling.text ( ) ) && platform::map_file ( sibling.text ( ), false, part_map ) && part_map.data ) {

				view.data = part_map.data;
				view.size = part_map.size;

			}

		}

		if ( extract && match ) {

			for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

				if ( !base::same_text ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), match ) )
					continue;

				base::list < uint8_t > bytes;
				bool ok = assets::extract_asset ( archive, i, bytes );

				append ( report, base::writer ( ).add ( ok ? L"extracted " : L"FAIL extract " ).add ( match ).add ( L" " ).number ( bytes.count ( ) ).add ( L" bytes" ) );

				if ( ok )
					files::write ( extract, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

			}

			write_text ( probe_out, report );

			return true;

		}

		append ( report, base::writer ( ).add ( assets::format_name ( archive.format ) ).add ( L" " ).number ( archive.entries.count ( ) ).add ( L" entries" ) );

		int32_t shown = 0;

		for ( const assets::asset_entry& entry : archive.entries ) {

			if ( shown < 400 && ( !match || base::contains_folded ( entry.path.get ( ), match ) ) ) {

				append ( report, base::writer ( ).add ( entry.path.get ( ) ).add ( L" part " ).number ( entry.part ).add ( L" at " ).number ( static_cast < int64_t > ( entry.offset ) ).add ( L" size " ).number ( static_cast < int64_t > ( entry.size ) ) );
				shown++;

			}

		}

		write_text ( probe_out, report );

		return true;

	}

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