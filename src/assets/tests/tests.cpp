#ifdef PLUMB_HARNESS

#include "assets/tests/tests.h"
#include "assets/model/model.h"
#include "assets/writers/writers.h"
#include "assets/decode/decode.h"
#include "assets/unity/unity.h"
#include "assets/source2/source2.h"
#include "assets/iostore/iostore.h"
#include "assets/kv3/kv3.h"
#include "assets/bcn/bcn.h"
#include "assets/bc6h/bc6h.h"
#include "assets/etc/etc.h"
#include "assets/exr/exr.h"
#include "assets/texture/texture.h"
#include "assets/audio/wave/wave.h"
#include "assets/audio/mp3/mp3.h"
#include "assets/panorama/panorama.h"
#include "render/camera/camera.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/gltf/gltf.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/particle_effect/particle_effect.h"
#include "assets/particle_schema/particle_schema.h"
#include "base/lz4/lz4.h"
#include "assets/resource_writer/resource_writer.h"
#include "assets/kv3_numbers/kv3_numbers.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/math/math.h"
#include "base/md5/md5.h"
#include "base/inflate/inflate.h"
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

	{

		const uint8_t abc_digest [ 16 ] = { 0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0, 0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72 };
		const uint8_t empty_digest [ 16 ] = { 0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04, 0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e };
		const uint8_t abc [ 3 ] = { 'a', 'b', 'c' };
		uint8_t digest [ 16 ];
		uint8_t empty [ 16 ];
		bool same = true;
		bool same_empty = true;

		base::md5 ( abc, 3, digest );
		base::md5 ( abc, 0, empty );

		for ( int32_t k = 0; k < 16; k++ ) {

			same = same && digest [ k ] == abc_digest [ k ];
			same_empty = same_empty && empty [ k ] == empty_digest [ k ];

		}

		verify ( same && same_empty, L"MD5 matches the reference digests" );
		verify ( base::wildcard_folded ( L"weapons/models/AWP/weapon_snip_awp.vmdl_c", L"*awp*.vmdl?c" ) && !base::wildcard_folded ( L"scripts/config.txt", L"*.vmdl_c" ) && base::wildcard_folded ( L"a.txt", L"*" ), L"wildcard search matches paths" );

		base::list < uint8_t > inner;
		base::list < uint8_t > outer;
		base::list < sample_file > wrapped;
		asset_archive outside;
		asset_archive inside;
		base::list < uint8_t > extracted;

		build_vpk ( files, inner );
		wrapped.emplace ( ).path = "packs/inner.vpk";
		wrapped [ 0 ].bytes = inner;
		build_vpk ( wrapped, outer );

		bool opened = open_archive_view ( outer.data ( ), static_cast < uint64_t > ( outer.count ( ) ), L"outer", outside ) && outside.entries.count ( ) == 1;
		bool pulled = opened && extract_asset ( outside, 0, extracted ) && open_archive_view ( extracted.data ( ), static_cast < uint64_t > ( extracted.count ( ) ), L"inner", inside );

		verify ( pulled && inside.entries.count ( ) == files.count ( ) && is_archive_path ( L"packs/inner.vpk" ), L"a VPK inside a VPK opens" );

		bool crc_good = pulled;

		for ( int32_t i = 0; pulled && i < inside.entries.count ( ); i++ ) {

			base::list < uint8_t > bytes;

			crc_good = crc_good && extract_asset ( inside, i, bytes ) && base::crc32 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) == static_cast < uint32_t > ( inside.entries [ static_cast < size_t > ( i ) ].extra );

		}

		verify ( crc_good, L"VPK entries carry matching CRC32 values" );

		base::list < uint8_t > kv3;
		const uint32_t ints [ 4 ] = { 2, 1, 0, 1 };
		const char* strings = "name\0awp\0";
		kv3_document document;

		put_u32 ( kv3, kv3_magic_base + 3 );

		for ( int32_t i = 0; i < 16; i++ )
			kv3.push ( 0 );

		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 4 );
		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 11 );
		put_u16 ( kv3, 1 );
		put_u16 ( kv3, 0 );
		put_u32 ( kv3, 27 );
		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 0 );
		put_u32 ( kv3, 0 );

		for ( int32_t i = 0; i < 4; i++ )
			put_u32 ( kv3, ints [ i ] );

		for ( int32_t i = 0; i < 9; i++ )
			kv3.push ( static_cast < uint8_t > ( strings [ i ] ) );

		kv3.push ( 9 );
		kv3.push ( 6 );

		const wchar_t* name = parse_kv3 ( kv3.data ( ), static_cast < uint64_t > ( kv3.count ( ) ), document ) ? kv3_string ( document, 0, L"name" ) : nullptr;

		verify ( name && base::same_text ( name, L"awp" ), L"a KeyValues3 v3 document parses" );

	}

	{

		const uint8_t bc1 [ 8 ] = { 0x00, 0xF8, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00 };
		uint8_t rgba [ 64 ];

		decode_bc1_block ( bc1, rgba, true );
		verify ( rgba [ 0 ] == 255 && rgba [ 1 ] == 0 && rgba [ 2 ] == 0 && rgba [ 63 ] == 255, L"a BC1 block decodes its first colour" );

		uint8_t bc7 [ 16 ] = { };
		int32_t at = 0;
		auto put_bits = [ & ] ( uint32_t value, int32_t count ) {

			for ( int32_t i = 0; i < count; i++, at++ ) {

				if ( ( value >> i ) & 1 )
					bc7 [ at >> 3 ] = static_cast < uint8_t > ( bc7 [ at >> 3 ] | ( 1 << ( at & 7 ) ) );

			}

		};

		put_bits ( 1u << 6, 7 );

		for ( int32_t i = 0; i < 8; i++ )
			put_bits ( 0x7F, 7 );

		put_bits ( 1, 1 );
		put_bits ( 1, 1 );
		decode_bc7_block ( bc7, rgba );
		verify ( rgba [ 0 ] == 255 && rgba [ 1 ] == 255 && rgba [ 2 ] == 255 && rgba [ 3 ] == 255 && rgba [ 60 ] == 255, L"a solid BC7 mode 6 block decodes to white" );

		uint8_t bc6 [ 16 ] = { };
		float hdr [ 64 ];

		at = 0;

		auto put_six = [ & ] ( uint32_t value, int32_t count ) {

			for ( int32_t i = 0; i < count; i++, at++ ) {

				if ( ( value >> i ) & 1 )
					bc6 [ at >> 3 ] = static_cast < uint8_t > ( bc6 [ at >> 3 ] | ( 1 << ( at & 7 ) ) );

			}

		};

		put_six ( 0x03, 5 );

		for ( int32_t i = 0; i < 6; i++ )
			put_six ( 1023, 10 );

		decode_bc6h_block ( bc6, hdr, false );
		verify ( hdr [ 0 ] > 65000.0f && hdr [ 2 ] > 65000.0f && hdr [ 3 ] == 1.0f, L"a BC6H mode 11 block decodes its endpoints" );

		const uint8_t etc [ 8 ] = { };
		const uint8_t eac [ 8 ] = { 128, 0, 0, 0, 0, 0, 0, 0 };

		decode_etc2_block ( etc, rgba, false );
		verify ( rgba [ 0 ] == 2 && rgba [ 1 ] == 2 && rgba [ 2 ] == 2, L"an ETC2 block decodes its base colour" );
		decode_eac_block ( eac, rgba, 3, false );
		verify ( rgba [ 3 ] == 128 && rgba [ 63 ] == 128, L"an EAC alpha block decodes its base value" );
		verify ( half_bits_to_float ( 0x3C00 ) == 1.0f && float_to_half ( 1.0f ) == 0x3C00 && float_to_half ( -2.0f ) == 0xC000, L"half floats convert both ways" );

		const float pixel [ 4 ] = { 1.0f, 0.5f, 0.25f, 1.0f };
		base::list < uint8_t > exr;

		verify ( build_exr ( pixel, 1, 1, exr ) && exr.count ( ) > 100 && exr [ 0 ] == 0x76 && exr [ 1 ] == 0x2F && exr [ 2 ] == 0x31 && exr [ 3 ] == 0x01, L"an EXR file starts with its magic" );

	}

	{

		sound_pcm pcm;
		base::list < uint8_t > wav;
		sound_info info;

		pcm.rate = 22050;
		pcm.channels = 2;

		for ( int32_t i = 0; i < 200; i++ )
			pcm.samples.push ( static_cast < int16_t > ( i * 100 - 10000 ) );

		build_wav ( pcm, wav );
		verify ( read_wav ( wav.data ( ), static_cast < uint64_t > ( wav.count ( ) ), info ) && info.rate == 22050 && info.channels == 2 && info.frames == 100, L"a written WAV reads back with its rate, channels and length" );

		const uint8_t adpcm [ 8 ] = { 0, 16, 0, 100, 0, 50, 0, 0x00 };
		sound_pcm decoded;

		verify ( decode_ms_adpcm ( adpcm, 8, 1, 8, decoded ) && decoded.samples.count ( ) == 4 && decoded.samples [ 0 ] == 50 && decoded.samples [ 1 ] == 100 && decoded.samples [ 3 ] == 100, L"an MS ADPCM block decodes its header samples and predictions" );

		const uint8_t code [ 1 ] = { 0x40 };
		mp3_bits bits = { code, 1, 0 };
		int32_t x = -1;
		int32_t y = -1;

		verify ( mp3_huffman_pair ( bits, 1, x, y ) && x == 1 && y == 0 && bits.pos == 2, L"an MP3 Huffman code walks its tree to the right pair" );

		base::list < uint8_t > frame;
		mp3_header header;

		frame.resize ( 417 * 3 );

		for ( int32_t f = 0; f < 3; f++ ) {

			frame [ static_cast < size_t > ( f * 417 ) ] = 0xFF;
			frame [ static_cast < size_t > ( f * 417 + 1 ) ] = 0xFB;
			frame [ static_cast < size_t > ( f * 417 + 2 ) ] = 0x90;
			frame [ static_cast < size_t > ( f * 417 + 3 ) ] = 0xC4;

		}

		verify ( read_mp3_header ( frame.data ( ), 417, header ) && !header.lsf && header.rate == 44100 && header.bitrate == 128 && header.channels == 1 && header.length == 417, L"an MP3 frame header gives its rate, bitrate, channels and length" );

		sound_pcm silent;
		bool quiet = decode_mp3 ( frame.data ( ), static_cast < uint64_t > ( frame.count ( ) ), silent ) && silent.channels == 1 && silent.rate == 44100 && silent.samples.count ( ) == 1152 * 3;

		for ( int16_t sample : silent.samples )
			quiet = quiet && sample == 0;

		verify ( quiet, L"empty MP3 frames decode to silence of the right length" );

	}

	{

		const uint8_t utf8 [ 7 ] = { 0xEF, 0xBB, 0xBF, 'a', 0xC3, 0xA9, '\r' };
		base::list < wchar_t > wide;

		append_utf8 ( utf8, 7, wide );
		verify ( wide.count ( ) == 2 && wide [ 0 ] == L'a' && wide [ 1 ] == 0x00E9, L"UTF-8 text decodes without its BOM and carriage returns" );

		base::list < wchar_t > css;

		append_wide ( L".a{b:c;d:\"x;y\"}", css );
		format_css ( css );
		css.push ( 0 );
		verify ( base::same_text ( css.data ( ), L".a {\n\tb:c;\n\td:\"x;y\";\n}\n\n" ), L"a minified style sheet is laid out one rule per line, leaving strings alone" );

		kv3_document document;
		kv3_node root;
		kv3_node number;
		kv3_node list;
		kv3_node first;
		kv3_node second;

		document.strings.push ( base::text ( ) );
		document.strings.push ( base::text ( ) );
		document.strings [ 0 ].set ( L"a" );
		document.strings [ 1 ].set ( L"b c" );
		root.kind = kv3_kind::OBJECT;
		root.first = 0;
		root.count = 2;
		number.kind = kv3_kind::INTEGER;
		number.key = 0;
		number.integer = -3;
		list.kind = kv3_kind::ARRAY;
		list.key = 1;
		list.first = 2;
		list.count = 2;
		first.kind = kv3_kind::REAL;
		first.real = 1.5;
		second.kind = kv3_kind::BOOLEAN;
		second.integer = 1;
		document.nodes.push ( root );
		document.nodes.push ( number );
		document.nodes.push ( list );
		document.nodes.push ( first );
		document.nodes.push ( second );
		document.links.push ( 1 );
		document.links.push ( 2 );
		document.links.push ( 3 );
		document.links.push ( 4 );

		base::list < wchar_t > text;

		kv3_text ( document, 0, 0, text );
		text.push ( 0 );
		verify ( base::same_text ( text.data ( ), L"{\n\ta = -3\n\t\"b c\" = [ 1.5, true ]\n}" ), L"KeyValues3 data is written back as valid text" );

	}

	{

		model_mesh model;
		model_part& part = model.parts.emplace ( );
		model_bone& bone = model.bones.emplace ( );

		for ( int32_t i = 0; i < 3; i++ ) {

			model_vertex& vertex = model.vertices.emplace ( );

			vertex.position [ 0 ] = static_cast < float > ( i );
			vertex.position [ 1 ] = i == 2 ? 1.0f : 0.0f;
			vertex.normal [ 2 ] = 1.0f;
			vertex.weights [ 0 ] = 1.0f;
			model.indices.push ( static_cast < uint32_t > ( i ) );

		}

		part.index_count = 3;
		bone.name.set ( L"root" );
		bone.world [ 0 ] = 1.0f;
		bone.world [ 5 ] = 1.0f;
		bone.world [ 10 ] = 1.0f;
		bone.world [ 15 ] = 1.0f;
		model.skinned = true;

		gltf_input input;
		gltf_clip& clip = input.clips.emplace ( );
		base::list < uint8_t > glb;
		gltf_summary summary;
		base::text problem;

		input.model = &model;
		input.name.set ( L"test" );
		input.parts.push ( 0 );
		input.part_materials.push ( -1 );
		clip.frames = 2;
		clip.poses.emplace ( );
		clip.poses.emplace ( );

		bool built = build_glb ( input, glb ) && read_glb_summary ( glb.data ( ), static_cast < uint64_t > ( glb.count ( ) ), summary, problem );

		verify ( built && summary.primitives == 1 && summary.vertices == 3 && summary.joints == 1 && summary.animations == 1 && summary.nodes == 2, L"a skinned model writes a glTF binary that reads back with its mesh, skin and animation" );

		float rigid [ 16 ] = { 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 3.0f, 4.0f, 5.0f, 1.0f };
		float inverse [ 16 ] = { };
		float back [ 16 ] = { };

		invert_rigid ( rigid, inverse );
		render::multiply_matrix ( rigid, inverse, back );
		verify ( math::abs ( back [ 0 ] - 1.0f ) < 1e-5f && math::abs ( back [ 12 ] ) < 1e-5f && math::abs ( back [ 13 ] ) < 1e-5f && math::abs ( back [ 5 ] - 1.0f ) < 1e-5f, L"a bone's inverse bind matrix undoes its rotation and translation" );

	}

	{

		particle_scene scene;
		particle_entry& entry = scene.entries.emplace ( );
		particle_op& emitter = entry.system.emitters.emplace ( );
		particle_op& life = entry.system.initializers.emplace ( );
		particle_op& decay = entry.system.operators.emplace ( );

		emitter.kind = particle_kind::EMIT_INSTANT;
		emitter.inputs [ 0 ].value = 10.0f;
		life.kind = particle_kind::INIT_LIFETIME;
		life.scalars [ 0 ] = 0.5f;
		life.scalars [ 1 ] = 0.5f;
		decay.kind = particle_kind::OP_DECAY;
		reset_particle_scene ( scene );

		for ( int32_t i = 0; i < 15; i++ )
			step_particle_scene ( scene, particle_step );

		int32_t early = live_particles ( scene );

		for ( int32_t i = 0; i < 30; i++ )
			step_particle_scene ( scene, particle_step );

		verify ( early == 10 && live_particles ( scene ) == 0, L"an instant emitter spawns its particles and decay removes them after their lifetime" );

		particle_scene flash;
		particle_entry& flash_entry = flash.entries.emplace ( );
		particle_op& flash_emit = flash_entry.system.emitters.emplace ( );
		particle_op& flash_life = flash_entry.system.initializers.emplace ( );

		flash_emit.kind = particle_kind::EMIT_INSTANT;
		flash_emit.inputs [ 0 ].value = 5.0f;
		flash_life.kind = particle_kind::INIT_LIFETIME;
		flash_life.scalars [ 0 ] = flash_life.scalars [ 1 ] = 0.01f;
		flash_entry.system.operators.emplace ( ).kind = particle_kind::OP_DECAY;
		reset_particle_scene ( flash );
		step_particle_scene ( flash, particle_step );

		int32_t born = live_particles ( flash );

		step_particle_scene ( flash, particle_step );
		verify ( born == 5 && live_particles ( flash ) == 0, L"particles shorter than a step still show in the frame they are born" );

		particle_scene points;
		particle_entry& points_entry = points.entries.emplace ( );
		particle_op& place = points_entry.system.pre_emission.emplace ( );
		particle_op& measure = points_entry.system.pre_emission.emplace ( );

		place.kind = particle_kind::PRE_SET_CP;
		place.scalars [ 0 ] = 3.0f;
		place.vectors [ 0 ] [ 0 ] = 10.0f;
		measure.kind = particle_kind::PRE_CP_DISTANCE;
		measure.control = 0;
		measure.second = 4;
		measure.scalars [ 1 ] = 20.0f;
		measure.scalars [ 3 ] = 1.0f;
		measure.scalars [ 4 ] = 3.0f;
		points.control_base [ 0 ] [ 2 ] = 5.0f;
		reset_particle_scene ( points );
		step_particle_scene ( points, particle_step );
		verify ( points.control [ 3 ] [ 0 ] == 10.0f && points.control [ 3 ] [ 2 ] == 5.0f && math::abs ( points.control [ 4 ] [ 0 ] - 0.5f ) < 1e-5f, L"pre-emission operators place control points and write their distance into another" );

		particle_scene stopped;
		particle_entry& stopped_entry = stopped.entries.emplace ( );
		particle_op& stream = stopped_entry.system.emitters.emplace ( );
		particle_op& stop = stopped_entry.system.pre_emission.emplace ( );

		stream.kind = particle_kind::EMIT_CONTINUOUS;
		stream.inputs [ 0 ].value = 100.0f;
		stop.kind = particle_kind::PRE_STOP_AFTER;
		stop.inputs [ 0 ].value = 0.1f;
		reset_particle_scene ( stopped );

		for ( int32_t i = 0; i < 30; i++ )
			step_particle_scene ( stopped, particle_step );

		verify ( live_particles ( stopped ) >= 9 && live_particles ( stopped ) <= 12, L"stop after duration ends emission at its time" );

		particle_scene kin;
		particle_entry& kin_parent = kin.entries.emplace ( );
		particle_entry& kin_child = kin.entries.emplace ( );
		particle_op& kin_emit = kin_parent.system.emitters.emplace ( );
		particle_op& kin_offset = kin_parent.system.initializers.emplace ( );
		particle_op& kin_hand = kin_parent.system.operators.emplace ( );

		kin_child.path.set ( L"particles/child.vpcf" );
		kin_parent.system.children.emplace ( ).path.set ( L"particles/child.vpcf" );
		kin_parent.system.children.emplace ( ).path.set ( L"particles/child.vpcf" );
		kin_emit.kind = particle_kind::EMIT_INSTANT;
		kin_emit.inputs [ 0 ].value = 2.0f;
		kin_offset.kind = particle_kind::INIT_OFFSET;
		kin_offset.vectors [ 0 ] [ 0 ] = kin_offset.vectors [ 1 ] [ 0 ] = 5.0f;
		kin_hand.kind = particle_kind::OP_CHILD_CP;
		kin_hand.scalars [ 0 ] = 2.0f;
		kin_hand.scalars [ 1 ] = 2.0f;
		reset_particle_scene ( kin );
		step_particle_scene ( kin, particle_step );

		bool handed = kin.instances.count ( ) == 3 && kin.instances [ 0 ].local [ 2 ] [ 0 ] == 0.0f;

		for ( int32_t k = 1; handed && k < 3; k++ )
			handed = kin.instances [ static_cast < size_t > ( k ) ].local [ 2 ] [ 0 ] == 5.0f;

		verify ( handed, L"per-child control points carry parent particle positions into each child system" );

		particle_scene drops;
		particle_entry& drop_parent = drops.entries.emplace ( );
		particle_entry& drop_child = drops.entries.emplace ( );
		particle_op& drop_emit = drop_parent.system.emitters.emplace ( );
		particle_op& drop_life = drop_parent.system.initializers.emplace ( );
		particle_op& drop_offset = drop_parent.system.initializers.emplace ( );
		particle_op& splash_emit = drop_child.system.emitters.emplace ( );

		drop_child.path.set ( L"particles/splash.vpcf" );
		drop_parent.system.children.emplace ( ).path.set ( L"particles/splash.vpcf" );
		drop_parent.system.operators.emplace ( ).kind = particle_kind::OP_DECAY;
		drop_emit.kind = particle_kind::EMIT_INSTANT;
		drop_emit.inputs [ 0 ].value = 5.0f;
		drop_life.kind = particle_kind::INIT_LIFETIME;
		drop_life.scalars [ 0 ] = drop_life.scalars [ 1 ] = 0.01f;
		drop_offset.kind = particle_kind::INIT_OFFSET;
		drop_offset.vectors [ 0 ] [ 1 ] = drop_offset.vectors [ 1 ] [ 1 ] = 7.0f;
		splash_emit.kind = particle_kind::EMIT_INSTANT;
		splash_emit.inputs [ 0 ].value = 2.0f;
		splash_emit.scalars [ 0 ] = 1.0f;
		particle_op& from_killed = drop_child.system.initializers.emplace ( );

		from_killed.kind = particle_kind::INIT_FROM_KILLED;
		from_killed.field = -1;
		reset_particle_scene ( drops );
		step_particle_scene ( drops, particle_step );
		step_particle_scene ( drops, particle_step );

		bool splashed = drops.instances.count ( ) == 2 && drops.instances [ 1 ].particles.count ( ) == 10;

		for ( const particle& item : drops.instances.count ( ) == 2 ? drops.instances [ 1 ].particles : drops.instances [ 0 ].particles )
			splashed = splashed && item.position [ 1 ] == 7.0f;

		verify ( splashed, L"child emitters spawn from killed parent particles at the place each one died" );

		particle_scene grounded;
		particle_system& ground_system = grounded.entries.emplace ( ).system;

		{

			particle_op& op = ground_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 3.0f;

		}

		{

			particle_op& op = ground_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_OFFSET;
			op.vectors [ 0 ] [ 0 ] = op.vectors [ 1 ] [ 0 ] = 3.0f;
			op.vectors [ 0 ] [ 1 ] = op.vectors [ 1 ] [ 1 ] = 4.0f;

		}

		{

			particle_op& op = ground_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_VELOCITY_RADIAL;
			op.scalars [ 0 ] = op.scalars [ 1 ] = 10.0f;
			op.vectors [ 0 ] [ 0 ] = op.vectors [ 0 ] [ 1 ] = op.vectors [ 0 ] [ 2 ] = 1.0f;

		}

		{

			particle_op& op = ground_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_ORIENT_CP;
			op.field = 4;

		}

		{

			particle_op& op = ground_system.operators.emplace ( );

			op.kind = particle_kind::OP_GROUND;
			op.inputs [ 0 ].value = 2.0f;

		}

		{

			particle_op& op = ground_system.operators.emplace ( );

			op.kind = particle_kind::OP_MODEL_CPS;
			op.scalars [ 0 ] = 5.0f;
			op.scalars [ 1 ] = 2.0f;

		}

		reset_particle_scene ( grounded );
		step_particle_scene ( grounded, particle_step );

		bool placed = grounded.instances.count ( ) == 1 && grounded.instances [ 0 ].particles.count ( ) == 3;

		if ( placed ) {

			const particle_instance& owner = grounded.instances [ 0 ];
			const particle& first = owner.particles [ 0 ];
			particle copy = first;
			const float* roll = particle_scalar ( copy, 4 );

			placed = math::abs ( first.position [ 2 ] - 2.0f ) < 1e-4f && math::abs ( first.velocity [ 0 ] - 6.0f ) < 1e-3f && math::abs ( first.velocity [ 1 ] - 8.0f ) < 1e-3f;
			placed = placed && roll && math::abs ( *roll - math::atan2 ( 4.0f, 3.0f ) ) < 1e-4f;
			placed = placed && math::abs ( owner.local [ 5 ] [ 0 ] - first.position [ 0 ] ) < 1e-4f && math::abs ( owner.local [ 6 ] [ 1 ] - owner.particles [ 1 ].position [ 1 ] ) < 1e-4f;

		}

		verify ( placed, L"radial velocity, orient to a control point, place on ground and control points from particles simulate" );

		particle_scene pointed;
		particle_system& point_system = pointed.entries.emplace ( ).system;

		{

			particle_op& op = point_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 2.0f;

		}

		{

			particle_op& op = point_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_OFFSET;
			op.vectors [ 1 ] [ 0 ] = 50.0f;
			op.vectors [ 1 ] [ 1 ] = 50.0f;

		}

		{

			particle_op& op = point_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_EXPRESSION;
			op.field = 3;
			op.second = static_cast < int32_t > ( scalar_expression::MULTIPLY );
			op.inputs [ 0 ].value = 3.0f;
			op.inputs [ 1 ].value = 4.0f;

		}

		{

			particle_op& op = point_system.operators.emplace ( );

			op.kind = particle_kind::OP_POINT_NEXT;
			op.field = 21;
			op.inputs [ 0 ].value = 1.0f;

		}

		reset_particle_scene ( pointed );
		step_particle_scene ( pointed, particle_step );

		bool pointing = pointed.instances.count ( ) == 1 && pointed.instances [ 0 ].particles.count ( ) == 2;

		if ( pointing ) {

			const particle& a = pointed.instances [ 0 ].particles [ 0 ];
			const particle& b = pointed.instances [ 0 ].particles [ 1 ];
			float way [ 3 ] = { b.position [ 0 ] - a.position [ 0 ], b.position [ 1 ] - a.position [ 1 ], b.position [ 2 ] - a.position [ 2 ] };
			float length = math::sqrt ( way [ 0 ] * way [ 0 ] + way [ 1 ] * way [ 1 ] + way [ 2 ] * way [ 2 ] );
			float dot = length > 1e-4f ? ( way [ 0 ] * a.normal [ 0 ] + way [ 1 ] * a.normal [ 1 ] + way [ 2 ] * a.normal [ 2 ] ) / length : 0.0f;

			pointing = math::abs ( a.radius - 12.0f ) < 1e-4f && dot > 0.999f;

		}

		verify ( pointing, L"scalar expression initializers and point vector at next particle simulate" );

		particle_scene spiral;
		particle_system& spiral_system = spiral.entries.emplace ( ).system;

		{

			particle_op& op = spiral_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 4.0f;

		}

		{

			particle_op& op = spiral_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_SPIRAL;
			op.scalars [ 0 ] = 4.0f;
			op.scalars [ 1 ] = 10.0f;
			op.scalars [ 2 ] = op.scalars [ 3 ] = 5.0f;

		}

		{

			particle_op& op = spiral_system.operators.emplace ( );

			op.kind = particle_kind::OP_VELOCITY_VECTOR;
			op.field = 21;
			op.scalars [ 0 ] = 2.0f;
			op.scalars [ 1 ] = 1.0f;

		}

		reset_particle_scene ( spiral );
		step_particle_scene ( spiral, particle_step );

		bool spiraled = spiral.instances.count ( ) == 1 && spiral.instances [ 0 ].particles.count ( ) == 4;

		for ( int32_t k = 0; spiraled && k < 4; k++ ) {

			const particle& item = spiral.instances [ 0 ].particles [ static_cast < size_t > ( k ) ];
			float reach = math::sqrt ( item.position [ 0 ] * item.position [ 0 ] + item.position [ 1 ] * item.position [ 1 ] + item.position [ 2 ] * item.position [ 2 ] );
			float normal = math::sqrt ( item.normal [ 0 ] * item.normal [ 0 ] + item.normal [ 1 ] * item.normal [ 1 ] + item.normal [ 2 ] * item.normal [ 2 ] );

			spiraled = reach > 9.9f && reach < 10.2f && math::abs ( normal - 2.0f ) < 1e-3f;

			for ( int32_t j = 0; spiraled && j < k; j++ )
				spiraled = math::abs ( spiral.instances [ 0 ].particles [ static_cast < size_t > ( j ) ].position [ 2 ] - item.position [ 2 ] ) > 1.0f;

		}

		particle_scene spread;
		particle_system& spread_system = spread.entries.emplace ( ).system;

		{

			particle_op& op = spread_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 4.0f;

		}

		{

			particle_op& op = spread_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_FROM_CPS;
			op.scalars [ 0 ] = 1.0f;
			op.scalars [ 1 ] = 2.0f;
			op.scalars [ 2 ] = 3.0f;

		}

		spread.control [ 2 ] [ 0 ] = spread.control_base [ 2 ] [ 0 ] = 20.0f;
		spread.control [ 3 ] [ 0 ] = spread.control_base [ 3 ] [ 0 ] = -20.0f;
		reset_particle_scene ( spread );
		step_particle_scene ( spread, particle_step );

		int32_t at_two = 0;
		int32_t at_three = 0;

		for ( const particle& item : spread.instances.empty ( ) ? spread.instances.emplace ( ).particles : spread.instances [ 0 ].particles ) {

			at_two += item.position [ 0 ] > 19.0f ? 1 : 0;
			at_three += item.position [ 0 ] < -19.0f ? 1 : 0;

		}

		verify ( spiraled && at_two == 2 && at_three == 2, L"spiral sphere spawning, spawning across control points and velocity to vector simulate" );

		particle_scene enabled;

		enabled.entries.emplace ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			particle_entry& made = enabled.entries.emplace ( );

			made.path.set ( base::writer ( ).add ( L"particles/part" ).number ( k ).add ( L".vpcf" ).text ( ) );

		}

		for ( int32_t k = 0; k < 3; k++ )
			enabled.entries [ 0 ].system.children.emplace ( ).path.set ( base::writer ( ).add ( L"particles/part" ).number ( k ).add ( L".vpcf" ).text ( ) );

		{

			particle_op& op = enabled.entries [ 0 ].system.pre_emission.emplace ( );

			op.kind = particle_kind::PRE_ENABLE_CHILDREN;
			op.scalars [ 1 ] = 1.0f;
			op.inputs [ 0 ].value = 1.0f;

		}

		reset_particle_scene ( enabled );

		bool gated = enabled.instances.count ( ) == 2 && enabled.instances [ 1 ].entry == 2;

		verify ( gated, L"enable children from parent particle count starts only the children it names" );

		particle_scene gravity;
		particle_system& gravity_system = gravity.entries.emplace ( ).system;
		particle_op& gravity_op = gravity_system.pre_emission.emplace ( );

		gravity_op.kind = particle_kind::PRE_GRAVITY_CP;
		gravity_op.scalars [ 0 ] = 4.0f;
		gravity_op.scalars [ 1 ] = 50.0f;
		reset_particle_scene ( gravity );
		step_particle_scene ( gravity, particle_step );

		bool fallen = gravity.instances.count ( ) == 1 && gravity.instances [ 0 ].local [ 4 ] [ 2 ] == -50.0f && gravity.instances [ 0 ].local [ 4 ] [ 0 ] == 0.0f;

		verify ( fallen, L"set gravity to CP places a control point below its input" );

		particle_scene path;
		particle_system& path_system = path.entries.emplace ( ).system;

		{

			particle_op& op = path_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 3.0f;

		}

		{

			particle_op& op = path_system.operators.emplace ( );

			op.kind = particle_kind::OP_PATH;
			op.scalars [ 1 ] = 1.0f;
			op.scalars [ 3 ] = 1.0f;

		}

		path.control [ 1 ] [ 0 ] = path.control_base [ 1 ] [ 0 ] = 30.0f;
		reset_particle_scene ( path );
		step_particle_scene ( path, particle_step );

		bool spaced = path.instances.count ( ) == 1 && path.instances [ 0 ].particles.count ( ) == 3;

		for ( int32_t k = 0; spaced && k < 3; k++ )
			spaced = math::abs ( path.instances [ 0 ].particles [ static_cast < size_t > ( k ) ].position [ 0 ] - 15.0f * static_cast < float > ( k ) ) < 1e-3f;

		verify ( spaced, L"maintain sequential path spreads particles evenly between two control points" );

		particle_scene looped;
		particle_system& loop_system = looped.entries.emplace ( ).system;

		{

			particle_op& op = loop_system.emitters.emplace ( );

			op.kind = particle_kind::EMIT_INSTANT;
			op.inputs [ 0 ].value = 1.0f;

		}

		{

			particle_op& op = loop_system.initializers.emplace ( );

			op.kind = particle_kind::INIT_OFFSET;
			op.vectors [ 0 ] [ 0 ] = op.vectors [ 1 ] [ 0 ] = 150.0f;

		}

		{

			particle_op& op = loop_system.operators.emplace ( );

			op.kind = particle_kind::OP_LOOP_SPHERE;
			op.scalars [ 0 ] = 100.0f;

		}

		reset_particle_scene ( looped );
		step_particle_scene ( looped, particle_step );

		bool wrapped = looped.instances.count ( ) == 1 && looped.instances [ 0 ].particles.count ( ) == 1 && math::abs ( looped.instances [ 0 ].particles [ 0 ].position [ 0 ] + 50.0f ) < 1e-3f;

		verify ( wrapped, L"movement loop inside sphere wraps a particle that leaves the sphere to the far side" );

		particle_scene speedy;
		particle_system& speed_system = speedy.entries.emplace ( ).system;
		particle_op& speed_op = speed_system.pre_emission.emplace ( );

		speed_op.kind = particle_kind::PRE_SPEED_CP;
		speed_op.control = 3;
		speed_op.second = 5;
		speed_op.scalars [ 1 ] = 10.0f / particle_step;
		speed_op.scalars [ 3 ] = 1.0f;
		reset_particle_scene ( speedy );
		step_particle_scene ( speedy, particle_step );

		float resting = speedy.instances.empty ( ) ? -1.0f : speedy.instances [ 0 ].local [ 5 ] [ 0 ];

		speedy.control_base [ 3 ] [ 0 ] = 10.0f;
		step_particle_scene ( speedy, particle_step );

		float moving = speedy.instances.empty ( ) ? -1.0f : speedy.instances [ 0 ].local [ 5 ] [ 0 ];

		verify ( resting == 0.0f && math::abs ( moving - 1.0f ) < 1e-3f, L"remap speed to CP reads how fast a control point moves" );

		particle_scene drawn;
		particle_entry& drawn_entry = drawn.entries.emplace ( );
		particle_renderer& sprite = drawn_entry.system.renderers.emplace ( );
		particle_instance& drawn_instance = drawn.instances.emplace ( );
		base::list < float > drawn_vertices;
		base::list < int32_t > drawn_batches;
		const float tilted_right [ 3 ] = { 1.0f, 0.0f, 0.0f };
		const float tilted_up [ 3 ] = { 0.0f, 0.70710678f, -0.70710678f };
		const float tilted_forward [ 3 ] = { 0.0f, -0.70710678f, -0.70710678f };

		drawn_instance.entry = 0;
		drawn_instance.particles.emplace ( );
		sprite.orient = particle_orient::SCREEN_Z;
		particle_quads ( drawn, tilted_right, tilted_up, tilted_forward, drawn_vertices, drawn_batches );

		bool upright = drawn_vertices.count ( ) == 6 * particle_vertex_floats && math::abs ( drawn_vertices [ 0 ] + 5.0f ) < 1e-3f && math::abs ( drawn_vertices [ 1 ] + 5.0f ) < 1e-3f && math::abs ( drawn_vertices [ 2 ] ) < 1e-3f;

		sprite.orient = particle_orient::NORMAL;
		particle_quads ( drawn, tilted_right, tilted_up, tilted_forward, drawn_vertices, drawn_batches );

		bool lying = drawn_vertices.count ( ) == 6 * particle_vertex_floats;

		for ( int32_t v = 0; lying && v < 6; v++ )
			lying = math::abs ( drawn_vertices [ static_cast < size_t > ( v * particle_vertex_floats + 1 ) ] ) < 1e-3f;

		verify ( upright && lying, L"sprites stand upright for screen Z alignment and lie in the particle normal plane" );

		const float straight_right [ 3 ] = { 1.0f, 0.0f, 0.0f };
		const float straight_up [ 3 ] = { 0.0f, 1.0f, 0.0f };
		const float straight_forward [ 3 ] = { 0.0f, 0.0f, -1.0f };

		sprite.draw = particle_draw::TRAILS;
		sprite.length_scale = 2.0f;
		sprite.taper = 0.5f;
		sprite.tail_alpha = 0.5f;
		sprite.tail_color [ 0 ] = 0.0f;
		drawn_instance.particles [ 0 ].velocity [ 2 ] = 100.0f;
		drawn_instance.particles [ 0 ].age = 1.0f;
		particle_quads ( drawn, straight_right, straight_up, straight_forward, drawn_vertices, drawn_batches );

		bool tailed = drawn_vertices.count ( ) == 6 * particle_vertex_floats;

		if ( tailed ) {

			const float* tail_a = &drawn_vertices [ 0 ];
			const float* tail_b = &drawn_vertices [ static_cast < size_t > ( particle_vertex_floats ) ];
			const float* head_c = &drawn_vertices [ static_cast < size_t > ( 2 * particle_vertex_floats ) ];

			tailed = math::abs ( tail_a [ 1 ] + 20.0f ) < 1e-3f && math::abs ( math::abs ( tail_a [ 0 ] - tail_b [ 0 ] ) - 5.0f ) < 1e-3f && tail_a [ 5 ] == 0.0f && math::abs ( tail_a [ 8 ] - 0.5f ) < 1e-4f && head_c [ 5 ] == 1.0f && head_c [ 8 ] == 1.0f;

		}

		sprite.length_fade = 2.0f;
		particle_quads ( drawn, straight_right, straight_up, straight_forward, drawn_vertices, drawn_batches );

		bool faded = drawn_vertices.count ( ) == 6 * particle_vertex_floats && math::abs ( drawn_vertices [ 1 ] + 10.0f ) < 1e-3f;

		verify ( tailed && faded, L"trails scale, taper, fade in their length and shade their tail colour and alpha" );

		sprite.draw = particle_draw::ROPES;
		sprite.v_world = 20.0f;
		drawn_instance.particles [ 0 ].velocity [ 2 ] = 0.0f;
		drawn_instance.particles.emplace ( ).position [ 0 ] = 30.0f;
		drawn_instance.particles.emplace ( ).position [ 0 ] = 60.0f;
		drawn_instance.particles [ 1 ].id = 1;
		drawn_instance.particles [ 2 ].id = 2;
		particle_quads ( drawn, straight_right, straight_up, straight_forward, drawn_vertices, drawn_batches );

		bool tiled = drawn_vertices.count ( ) == 24 * particle_vertex_floats;
		float last_v = tiled ? drawn_vertices [ static_cast < size_t > ( 23 * particle_vertex_floats + 4 ) ] : -1.0f;

		verify ( tiled && math::abs ( last_v ) < 1e-4f, L"rope textures tile along the rope's length in world units" );

		sprite.v_world = 0.0f;
		sprite.tessellation = 1;
		sprite.flip_u = true;
		particle_quads ( drawn, straight_right, straight_up, straight_forward, drawn_vertices, drawn_batches );

		bool curved = drawn_vertices.count ( ) == 24 * particle_vertex_floats && math::abs ( drawn_vertices [ static_cast < size_t > ( 2 * particle_vertex_floats ) ] - 13.125f ) < 1e-3f;
		bool flipped = !drawn_vertices.empty ( ) && drawn_vertices [ 3 ] == 1.0f;

		verify ( curved && flipped, L"ropes tessellate into a smooth spline and texture controls flip U" );

		particle_scene stand_in_scene;
		particle_system stand_in_system;
		particle_instance parent_instance;
		particle_instance child_instance;
		particle_op& connect = stand_in_system.operators.emplace ( );
		particle_op& volume = stand_in_system.pre_emission.emplace ( );
		particle_op& radial = stand_in_system.pre_emission.emplace ( );
		particle_op& object_radius = stand_in_system.initializers.emplace ( );
		particle_op& model_sequence = stand_in_system.initializers.emplace ( );

		parent_instance.particles.emplace ( ).position [ 0 ] = 10.0f;
		parent_instance.particles.emplace ( ).position [ 0 ] = 50.0f;
		child_instance.source = &parent_instance;
		child_instance.local [ 6 ] [ 0 ] = 45.0f;
		connect.kind = particle_kind::OP_CONNECT_PARENT;
		connect.control = 6;
		connect.second = 5;
		volume.kind = particle_kind::PRE_MODEL_VOLUME;
		volume.second = 2;
		volume.scalars [ 1 ] = 1000.0f;
		volume.scalars [ 3 ] = 1000.0f;
		radial.kind = particle_kind::PRE_RADIAL_SCREEN;
		radial.second = 3;
		stand_in_scene.control_radius = 20.0f;
		stand_in_scene.viewer [ 0 ] = -100.0f;
		stand_in_scene.viewer [ 1 ] = 0.0f;
		stand_in_scene.viewer [ 2 ] = 0.0f;
		object_radius.kind = particle_kind::INIT_RADIUS_OBJECT;
		object_radius.scalars [ 0 ] = 1.0f;
		model_sequence.kind = particle_kind::INIT_SEQUENCE_MODEL;
		model_sequence.field = 9;
		model_sequence.scalars [ 1 ] = 99998.0f;
		model_sequence.scalars [ 2 ] = 1.0f;
		model_sequence.scalars [ 3 ] = 99999.0f;
		run_pre_emission ( stand_in_system, child_instance, stand_in_scene );

		particle spawned;

		spawn_particle ( stand_in_system, child_instance, spawned );

		bool connected = child_instance.local [ 5 ] [ 0 ] == 50.0f;
		bool sized = math::abs ( child_instance.local [ 2 ] [ 0 ] - 40.0f ) < 1e-3f;
		bool ringed = math::abs ( math::abs ( child_instance.local [ 3 ] [ 1 ] ) - 20.0f ) < 1e-3f && child_instance.local [ 3 ] [ 0 ] == 0.0f;

		verify ( connected && sized && ringed && math::abs ( spawned.radius - 20.0f ) < 1e-3f && spawned.sequence == 1.0f, L"control points follow the nearest parent particle, model volume and screen rings, and particles take the object radius and model sequence" );

		particle_scene turned;
		particle_entry& turned_entry = turned.entries.emplace ( );
		particle_op& orient = turned_entry.system.pre_emission.emplace ( );
		particle_op& aim = turned_entry.system.pre_emission.emplace ( );
		particle_op& turned_emit = turned_entry.system.emitters.emplace ( );
		particle_op& rotations = turned_entry.system.initializers.emplace ( );

		orient.kind = particle_kind::PRE_CP_ORIENT;
		orient.second = 1;
		orient.vectors [ 0 ] [ 1 ] = orient.vectors [ 1 ] [ 1 ] = 90.0f;
		aim.kind = particle_kind::PRE_CP_POINT_AT;
		aim.control = 0;
		aim.second = 2;
		turned.control_base [ 2 ] [ 1 ] = -50.0f;
		turned_emit.kind = particle_kind::EMIT_INSTANT;
		turned_emit.inputs [ 0 ].value = 1.0f;
		rotations.kind = particle_kind::INIT_ORIENT_ROTATIONS;
		rotations.control = 1;
		reset_particle_scene ( turned );
		step_particle_scene ( turned, particle_step );
		verify ( live_particles ( turned ) == 1 && math::abs ( turned.instances [ 0 ].particles [ 0 ].yaw - 90.0f * particle_degrees ) < 1e-4f && math::abs ( turned.instances [ 0 ].local_angles [ 2 ] [ 1 ] - 90.0f ) < 1e-3f, L"control point orientations are set, aimed at other control points and read into particle rotations" );

		particle_float remap;
		particle item;
		uint32_t random = 7;

		remap.source = particle_source::AGE_FRACTION;
		remap.remap = true;
		remap.in0 = 0.0f;
		remap.in1 = 1.0f;
		remap.out0 = 10.0f;
		remap.out1 = 20.0f;
		item.lifetime = 2.0f;
		item.age = 0.5f;
		verify ( math::abs ( evaluate_particle_float ( remap, item, 0.0f, random, 100 ) - 12.5f ) < 0.001f, L"a particle input remaps the particle's age into its output range" );

		float noise_low = 1.0f;
		float noise_high = 0.0f;
		bool noise_steady = true;

		for ( int32_t n = 0; n < 64; n++ ) {

			float at [ 3 ] = { static_cast < float > ( n ) * 3.7f, static_cast < float > ( n ) * -1.3f, 5.0f };
			float value = particle_noise ( at, 0.25f, 0.1f, 7u );

			noise_steady = noise_steady && value == particle_noise ( at, 0.25f, 0.1f, 7u );
			noise_low = base::min ( noise_low, value );
			noise_high = base::max ( noise_high, value );

		}

		verify ( noise_steady && noise_low >= 0.0f && noise_high <= 1.0f && noise_high - noise_low > 0.2f, L"noise stays in range, repeats for the same point and time, and varies across space" );

		particle sampled;
		particle_float typed;
		uint32_t typed_random = 3;

		sampled.id = 25;
		sampled.velocity [ 0 ] = 3.0f;
		sampled.velocity [ 1 ] = 4.0f;
		sampled.normal [ 1 ] = 0.5f;
		typed.source = particle_source::SPEED;

		bool speed_ok = math::abs ( evaluate_particle_float ( typed, sampled, 0.0f, typed_random, 100 ) - 5.0f ) < 1e-4f;

		typed.source = particle_source::NUMBER_FRACTION;

		bool fraction_ok = math::abs ( evaluate_particle_float ( typed, sampled, 0.0f, typed_random, 100 ) - 0.25f ) < 1e-4f;

		typed.source = particle_source::PARTICLE_NUMBER;

		bool number_ok = evaluate_particle_float ( typed, sampled, 0.0f, typed_random, 100 ) == 25.0f;

		typed.source = particle_source::VECTOR_COMPONENT;
		typed.attribute = 21;
		typed.component = 1;

		bool component_ok = evaluate_particle_float ( typed, sampled, 0.0f, typed_random, 100 ) == 0.5f;

		typed.source = particle_source::NOISE;
		typed.low = 10.0f;
		typed.high = 20.0f;
		typed.value = 0.1f;

		float noisy = evaluate_particle_float ( typed, sampled, 0.5f, typed_random, 100 );

		verify ( speed_ok && fraction_ok && number_ok && component_ok && noisy >= 10.0f && noisy <= 20.0f, L"float inputs read particle speed, particle number raw and normalized, a vector component and noise in its output range" );

		texture_sheet sheet;
		sheet_sequence& sequence = sheet.sequences.emplace ( );

		for ( int32_t f = 0; f < 4; f++ ) {

			sheet_frame& frame = sequence.frames.emplace ( );

			frame.time = 0.25f;
			frame.uv [ 0 ] = static_cast < float > ( f ) * 0.25f;

		}

		sequence.total = 1.0f;

		const sheet_frame* third = sheet_frame_at ( sheet, 0, 2.6f, false, 0.0f );
		const sheet_frame* fitted = sheet_frame_at ( sheet, 0, 0.0f, true, 0.99f );

		verify ( third && math::abs ( third->uv [ 0 ] - 0.5f ) < 0.001f && fitted && math::abs ( fitted->uv [ 0 ] - 0.75f ) < 0.001f, L"a sprite sheet picks the frame for a looping time and for a fitted lifetime" );

	}

	{

		render::orbit_camera camera;
		float before [ 3 ] = { };
		float after [ 3 ] = { };
		float direction [ 3 ] = { };

		camera.distance = 10.0f;
		render::orbit_eye ( camera, before );
		camera.yaw += 0.7f;
		camera.pitch -= 0.2f;
		render::orbit_keep_eye ( camera, before );
		render::orbit_eye ( camera, after );

		float drift = math::abs ( after [ 0 ] - before [ 0 ] ) + math::abs ( after [ 1 ] - before [ 1 ] ) + math::abs ( after [ 2 ] - before [ 2 ] );

		verify ( drift < 0.001f, L"looking around with the free camera keeps the eye in place" );

		render::orbit_direction ( camera, direction );
		render::orbit_fly ( camera, 2.0f, 0.0f, 1.0f );
		render::orbit_eye ( camera, before );

		float error = math::abs ( before [ 0 ] - ( after [ 0 ] - direction [ 0 ] * 2.0f ) ) + math::abs ( before [ 1 ] - ( after [ 1 ] - direction [ 1 ] * 2.0f + 1.0f ) ) + math::abs ( before [ 2 ] - ( after [ 2 ] - direction [ 2 ] * 2.0f ) );

		verify ( error < 0.001f, L"flying forward and up moves the eye along the view and up" );

		const float sun [ 3 ] = { 0.3f, 1.0f, 0.2f };
		const float middle [ 3 ] = { 5.0f, 2.0f, -3.0f };
		float shadow [ 16 ] = { };

		render::light_matrix ( sun, middle, 4.0f, shadow );

		auto project = [ & ] ( float x, float y, float z, float* out ) {

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = x * shadow [ c ] + y * shadow [ 4 + c ] + z * shadow [ 8 + c ] + shadow [ 12 + c ];

		};

		float centre [ 4 ] = { };
		float lit [ 4 ] = { };

		project ( middle [ 0 ], middle [ 1 ], middle [ 2 ], centre );
		project ( middle [ 0 ] + sun [ 0 ], middle [ 1 ] + sun [ 1 ], middle [ 2 ] + sun [ 2 ], lit );
		verify ( math::abs ( centre [ 0 ] ) < 0.001f && math::abs ( centre [ 1 ] ) < 0.001f && centre [ 2 ] > 0.0f && centre [ 2 ] < 1.0f && lit [ 2 ] < centre [ 2 ], L"the sun's shadow view centres the model and puts points toward the sun nearer" );

	}

	{

		kv3_tree start;
		kv3_item& top = start.items.emplace ( );

		top.kind = kv3_kind::OBJECT;
		top.id = start.next_id++;
		start.root = 0;
		tree_set_string ( start, tree_add ( start, 0, -1, kv3_kind::STRING, L"_class" ), L"CParticleSystemDefinition" );
		tree_set_number ( start, tree_add ( start, 0, -1, kv3_kind::INTEGER, L"m_nMaxParticles" ), 64.0 );

		int32_t list = tree_add ( start, 0, -1, kv3_kind::ARRAY, L"m_Operators" );

		const wchar_t* const names [ 3 ] = { L"C_OP_Decay", L"C_OP_BasicMovement", L"C_OP_FadeOutSimple" };

		for ( const wchar_t* name : names )
			tree_set_string ( start, tree_add ( start, tree_add ( start, list, -1, kv3_kind::OBJECT, nullptr ), -1, kv3_kind::STRING, L"_class" ), name );

		tree_add ( start, 0, -1, kv3_kind::ARRAY, L"m_Children" );

		kv3_document document;

		tree_to_document ( start, document );

		particle_effect effect;

		effect_begin ( effect, L"test" );
		effect_add_system ( effect, L"particles/test.vpcf", false, document );
		effect_commit ( effect, L"Open", 0 );

		auto snapshot = [ & ] ( base::list < wchar_t >& out ) {

			out.clear ( );

			for ( const effect_system& system : effect.systems ) {

				kv3_document written;

				tree_to_document ( system.tree, written );
				kv3_text ( written, 0, 0, out );
				out.push ( L'#' );

			}

		};

		auto same = [ ] ( const base::list < wchar_t >& a, const base::list < wchar_t >& b ) {

			if ( a.count ( ) != b.count ( ) )
				return false;

			for ( int32_t i = 0; i < a.count ( ); i++ )
				if ( a [ static_cast < size_t > ( i ) ] != b [ static_cast < size_t > ( i ) ] )
					return false;

			return true;

		};

		base::list < wchar_t > opened;
		base::list < wchar_t > now;
		kv3_tree& tree = effect.systems [ 0 ].tree;
		int32_t operators = tree_child ( tree, tree.root, L"m_Operators" );

		snapshot ( opened );

		kv3_document reread;
		kv3_tree back;
		base::list < wchar_t > original;

		kv3_text ( document, 0, 0, original );
		original.push ( L'#' );
		verify ( same ( opened, original ), L"an opened system writes back exactly as it was read" );

		int32_t limit = tree_child ( tree, tree.root, L"m_nMaxParticles" );

		for ( int32_t step = 1; step <= 5; step++ ) {

			tree_set_number ( tree, limit, 64.0 + step );
			effect_commit ( effect, L"Scrub", 77 );

		}

		verify ( effect.history.count ( ) == 2 && tree_number ( tree, tree.root, L"m_nMaxParticles", 0.0 ) == 69.0, L"dragging one field merges into a single undo step" );

		base::list < wchar_t > scrubbed;

		snapshot ( scrubbed );

		int32_t added = tree_add ( tree, operators, 1, kv3_kind::OBJECT, nullptr );

		tree_set_string ( tree, tree_add ( tree, added, -1, kv3_kind::STRING, L"_class" ), L"C_OP_Noise" );
		effect_commit ( effect, L"Add", 0 );

		int32_t first = tree.items [ static_cast < size_t > ( operators ) ].children [ 0 ];

		tree_move ( tree, first, operators, 4 );
		effect_commit ( effect, L"Move", 0 );
		tree_clone ( tree, tree.items [ static_cast < size_t > ( operators ) ].children [ 0 ], tree, operators, -1 );
		effect_commit ( effect, L"Duplicate", 0 );
		tree_remove ( tree, tree.items [ static_cast < size_t > ( operators ) ].children [ 1 ] );
		effect_commit ( effect, L"Remove", 0 );

		base::list < wchar_t > finished;

		snapshot ( finished );

		int32_t live = 0;

		for ( int32_t child : effect.systems [ 0 ].tree.items [ static_cast < size_t > ( tree_child ( effect.systems [ 0 ].tree, effect.systems [ 0 ].tree.root, L"m_Operators" ) ) ].children )
			live += effect.systems [ 0 ].tree.items [ static_cast < size_t > ( child ) ].alive ? 1 : 0;

		verify ( live == 4 && effect.history.count ( ) == 6 && effect_dirty ( effect ), L"adding, moving, duplicating and removing modules each make one history step" );

		while ( effect_undo ( effect ) ) { }

		snapshot ( now );
		verify ( effect.at == 0 && same ( now, opened ) && !effect_dirty ( effect ), L"undoing every step restores the opened system exactly" );

		while ( effect_redo ( effect ) ) { }

		snapshot ( now );
		verify ( same ( now, finished ), L"redoing every step restores the edited system exactly" );

		effect_jump ( effect, 1 );
		snapshot ( now );
		verify ( same ( now, scrubbed ), L"jumping in the history list lands on that exact state" );

		kv3_tree& again = effect.systems [ 0 ].tree;

		tree_set_bool ( again, tree_add ( again, again.root, -1, kv3_kind::BOOLEAN, L"m_bShouldSort" ), false );
		effect_commit ( effect, L"Branch", 0 );
		verify ( effect.history.count ( ) == 3 && !effect_redo ( effect ), L"a new edit after undo drops the redo steps" );

		base::list < effect_system > before;

		before = effect.systems;

		kv3_tree& linked = effect.systems [ 0 ].tree;
		int32_t children = tree_child ( linked, linked.root, L"m_Children" );
		int32_t child = tree_add ( linked, children, -1, kv3_kind::OBJECT, nullptr );

		tree_set_string ( linked, tree_add ( linked, child, -1, kv3_kind::STRING, L"m_ChildRef" ), L"particles/child.vpcf" );
		verify ( !effect_same_children ( before, effect.systems ), L"adding a child system counts as a structural change" );

		tree_set_number ( linked, tree_child ( linked, linked.root, L"m_nMaxParticles" ), 12.0 );
		before = effect.systems;
		tree_set_number ( linked, tree_child ( linked, linked.root, L"m_nMaxParticles" ), 13.0 );
		verify ( effect_same_children ( before, effect.systems ), L"editing a field is not a structural change" );

		tree_to_document ( effect.systems [ 0 ].tree, reread );
		verify ( tree_from_document ( reread, back ) && tree_live_count ( back ) == tree_live_count ( effect.systems [ 0 ].tree ), L"an edited tree reads back with the same live items" );

	}

	{

		const char* text = "S\t2\nC\tC_INIT_RandomColor\tinitializer\t5\nP\tm_ColorMin\tcolor\t5\t10 20 30 null\t\t\t\nP\tm_flTintPerc\tfloat\t3\t0.5\t0.000\t1.000\t\nP\tm_nTintBlendMode\tenum\t2\tPARTICLE_COLOR_BLEND_MULTIPLY\t\t\tPARTICLE_COLOR_BLEND_MULTIPLY,PARTICLE_COLOR_BLEND_REPLACE\nP\tm_bDisableOperator\tbool\t1\ttrue\t\t\t\nP\tm_nFieldOutput\tint\t5\t6\t6.000\t6.000\t\nP\tm_vecOffset\tvector3\t1\t\xE2\x88\x92" "1 2 3\t\t\t\nP\tm_hTexture\tresource\t1\tmaterials/a.vtex\t\t\t\nP\tm_flRadius\tfloat_input\t1\t\t\t\t\nC\tC_OP_RenderSprites\trenderer\t9\n";
		const char* help = "C_INIT_RandomColor\tPicks a color.\noption\tm_nTintBlendMode\tPARTICLE_COLOR_BLEND_ADD\n";
		particle_schema schema;

		bool parsed = schema_parse ( reinterpret_cast < const uint8_t* > ( text ), base::text_length ( text ), schema );

		schema_add_help ( reinterpret_cast < const uint8_t* > ( help ), base::text_length ( help ), schema );

		const schema_class* color = schema_find ( schema, L"C_INIT_RandomColor" );
		const schema_class* sprites = schema_find ( schema, L"C_OP_RenderSprites" );

		verify ( parsed && schema.systems == 2 && color && sprites && color->params.count ( ) == 8 && color->uses == 5, L"the particle schema parses classes, uses and fields" );
		verify ( color && base::same_text ( color->friendly.get ( ), L"Random Color" ) && color->category == schema_category::COLOR && sprites && sprites->category == schema_category::RENDER, L"module classes get friendly names and categories" );
		verify ( color && base::same_text ( color->help.get ( ), L"Picks a color." ) && sprites && sprites->help.get ( ) [ 0 ] != 0, L"help comes from the help table, with a fallback for the rest" );

		const schema_param* tint = schema_find_param ( color, L"m_nTintBlendMode" );
		const schema_param* perc = schema_find_param ( color, L"m_flTintPerc" );

		verify ( tint && tint->options.count ( ) == 3 && perc && perc->ranged && perc->high == 1.0 && base::same_text ( perc->label.get ( ), L"Tint Perc" ), L"enum options, ranges and labels are read, and extra options merge in" );

		base::writer shown;

		schema_enum_text ( L"PARTICLE_COLOR_BLEND_REPLACE", tint, shown );

		base::writer alone;

		schema_enum_text ( L"PF_NOISE_TURB_NONE", nullptr, alone );
		verify ( base::same_text ( shown.text ( ), L"Replace" ) && base::same_text ( alone.text ( ), L"None" ), L"enum values show without their shared prefix" );

		kv3_tree tree;
		kv3_item& top = tree.items.emplace ( );

		top.kind = kv3_kind::OBJECT;
		top.id = tree.next_id++;
		tree.root = 0;

		int32_t added = 0;
		bool typed = true;

		for ( const schema_param& param : color->params ) {

			int32_t made = schema_add_value ( tree, 0, param );

			if ( !schema_addable ( param ) ) {

				typed = typed && made < 0;

				continue;

			}

			added++;

			const kv3_item& item = tree.items [ static_cast < size_t > ( made ) ];

			switch ( param.type ) {

				case schema_type::BOOL: typed = typed && item.kind == kv3_kind::BOOLEAN && item.integer == 1; break;
				case schema_type::INT: typed = typed && item.kind == kv3_kind::INTEGER && item.integer == 6; break;
				case schema_type::FLOAT: typed = typed && item.kind == kv3_kind::REAL && item.real == 0.5; break;
				case schema_type::ENUM: typed = typed && item.kind == kv3_kind::STRING && base::same_text ( item.text.get ( ), L"PARTICLE_COLOR_BLEND_MULTIPLY" ); break;
				case schema_type::RESOURCE: typed = typed && item.kind == kv3_kind::STRING && base::same_text ( item.text.get ( ), L"materials/a.vtex" ); break;
				case schema_type::COLOR: typed = typed && item.kind == kv3_kind::ARRAY && item.children.count ( ) == 4 && tree.items [ static_cast < size_t > ( item.children [ 1 ] ) ].integer == 20 && tree.items [ static_cast < size_t > ( item.children [ 3 ] ) ].integer == 255; break;
				case schema_type::VECTOR: typed = typed && item.kind == kv3_kind::ARRAY && item.children.count ( ) == 3 && tree.items [ static_cast < size_t > ( item.children [ 0 ] ) ].real == -1.0; break;
				default: break;

			}

		}

		verify ( added == 7 && typed && tree_live_count ( tree ) == 1 + 7 + 7, L"schema defaults write each field type with the right KV3 kind and value" );

		kv3_tree input;
		kv3_item& object = input.items.emplace ( );

		object.kind = kv3_kind::OBJECT;
		object.id = input.next_id++;
		input.root = 0;
		tree_set_string ( input, tree_add ( input, 0, -1, kv3_kind::STRING, L"m_nType" ), L"PF_TYPE_PARTICLE_AGE" );
		tree_set_string ( input, tree_add ( input, 0, -1, kv3_kind::STRING, L"m_nMapType" ), L"PF_MAP_TYPE_REMAP" );

		bool remap = schema_input_visible ( input, 0, L"m_flInput0" ) && schema_input_visible ( input, 0, L"m_nMapType" ) && !schema_input_visible ( input, 0, L"m_flLiteralValue" ) && !schema_input_visible ( input, 0, L"m_flLOD0" ) && !schema_input_visible ( input, 0, L"m_flMultFactor" );

		tree_set_string ( input, tree_child ( input, 0, L"m_nType" ), L"PF_TYPE_LITERAL" );

		bool literal = schema_input_visible ( input, 0, L"m_flLiteralValue" ) && !schema_input_visible ( input, 0, L"m_flInput0" ) && schema_input_visible ( input, 0, L"m_nType" );

		verify ( remap && literal, L"float inputs show only the fields their type and map type use" );

	}

	{

		kv3_tree tree;
		kv3_item& top = tree.items.emplace ( );

		top.kind = kv3_kind::OBJECT;
		top.id = tree.next_id++;
		top.type = kv3_type_object;
		tree.root = 0;

		auto typed = [ & ] ( int32_t parent, const wchar_t* key, kv3_kind kind, uint8_t type ) {

			int32_t made = tree_add ( tree, parent, -1, kind, key );

			tree.items [ static_cast < size_t > ( made ) ].type = type;

			return made;

		};

		const uint8_t integer_types [ 8 ] = { kv3_type_int8, kv3_type_uint8, kv3_type_int16, kv3_type_uint16, kv3_type_int32, kv3_type_uint32, kv3_type_int64, kv3_type_uint64 };
		const int64_t integer_values [ 8 ] = { -100, 200, -30000, 60000, -2000000000, 4000000000ll, -9000000000000ll, 0x7FFFFFFFFFFFFFFFll };

		for ( int32_t i = 0; i < 8; i++ )
			tree.items [ static_cast < size_t > ( typed ( 0, base::writer ( ).add ( L"m_nValue" ).number ( i ).text ( ), kv3_kind::INTEGER, integer_types [ i ] ) ) ].integer = integer_values [ i ];

		tree.items [ static_cast < size_t > ( typed ( 0, L"m_nZero", kv3_kind::INTEGER, kv3_type_int64_zero ) ) ].integer = 0;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_nOne", kv3_kind::INTEGER, kv3_type_uint32_one ) ) ].integer = 1;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_flFloat", kv3_kind::REAL, kv3_type_float ) ) ].real = kv3_float_canonical ( 0.1 );
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_flDouble", kv3_kind::REAL, kv3_type_double ) ) ].real = 0.30000001192092893;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_flTiny", kv3_kind::REAL, kv3_type_double ) ) ].real = 1.5e-9;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_flOne", kv3_kind::REAL, kv3_type_double_one ) ) ].real = 1.0;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_bYes", kv3_kind::BOOLEAN, kv3_type_true ) ) ].integer = 1;
		tree.items [ static_cast < size_t > ( typed ( 0, L"m_bByte", kv3_kind::BOOLEAN, kv3_type_bool ) ) ].integer = 0;
		typed ( 0, L"m_Nothing", kv3_kind::NONE, kv3_type_null );

		int32_t resource = typed ( 0, L"m_hTexture", kv3_kind::STRING, kv3_type_string );

		tree.items [ static_cast < size_t > ( resource ) ].text = base::text ( L"materials/particle/\"smoke\"\\1.vtex" );
		tree.items [ static_cast < size_t > ( resource ) ].flag = 2;

		int32_t vector = typed ( 0, L"m_vecOffset", kv3_kind::ARRAY, kv3_type_byte_array );

		tree.items [ static_cast < size_t > ( vector ) ].element = kv3_type_float;

		for ( int32_t i = 0; i < 3; i++ )
			tree.items [ static_cast < size_t > ( typed ( vector, nullptr, kv3_kind::REAL, kv3_type_float ) ) ].real = kv3_float_canonical ( 0.25 * i - 1.0 );

		int32_t list = typed ( 0, L"m_Operators", kv3_kind::ARRAY, kv3_type_array );
		int32_t module = typed ( list, nullptr, kv3_kind::OBJECT, kv3_type_object );

		tree.items [ static_cast < size_t > ( typed ( module, L"_class", kv3_kind::STRING, kv3_type_string ) ) ].text = base::text ( L"C_OP_Decay" );

		int32_t blob = typed ( 0, L"m_Data", kv3_kind::BLOB, kv3_type_blob );

		for ( int32_t i = 0; i < 40; i++ )
			tree.items [ static_cast < size_t > ( blob ) ].blob.push ( static_cast < uint8_t > ( i * 7 ) );

		base::list < uint8_t > binary;
		kv3_document read_back;
		kv3_tree binary_tree;
		base::writer binary_where;

		kv3_write_binary ( tree, true, binary );

		bool binary_ok = parse_kv3 ( binary.data ( ), static_cast < uint64_t > ( binary.count ( ) ), read_back ) && tree_from_document ( read_back, binary_tree ) && kv3_trees_equal ( tree, tree.root, binary_tree, binary_tree.root, true, binary_where );

		verify ( binary_ok, base::writer ( ).add ( L"every KV3 value type, flag and typed array survives the binary writer and reader " ).add ( binary_where.text ( ) ).text ( ) );

		base::list < char > source;
		kv3_tree text_tree;
		base::text problem;
		base::writer text_where;

		kv3_write_text ( tree, source );

		bool text_ok = kv3_read_text ( reinterpret_cast < const uint8_t* > ( source.data ( ) ), static_cast < uint64_t > ( source.count ( ) ), text_tree, problem ) && kv3_trees_equal ( tree, tree.root, text_tree, text_tree.root, false, text_where );

		verify ( text_ok, base::writer ( ).add ( L"every KV3 value, string escape, flag and blob survives the text writer and parser " ).add ( problem.get ( ) ).add ( text_where.text ( ) ).text ( ) );

		base::list < uint8_t > resource_bytes;
		base::list < resource_block_out > blocks;
		uint16_t version = 0;

		build_particle_resource ( nullptr, 0, binary, resource_bytes );
		verify ( read_resource_blocks ( resource_bytes.data ( ), static_cast < uint64_t > ( resource_bytes.count ( ) ), blocks, version ) && blocks.count ( ) == 1 && blocks [ 0 ].fourcc == resource_data_fourcc && blocks [ 0 ].data.count ( ) == binary.count ( ), L"a new compiled resource holds the KV3 in its DATA block" );

		base::list < uint8_t > plain;
		base::list < uint8_t > packed;
		base::list < uint8_t > unpacked;

		for ( int32_t i = 0; i < 5000; i++ )
			plain.push ( static_cast < uint8_t > ( ( i % 97 ) * ( i % 13 == 0 ? 3 : 1 ) ) );

		base::lz4_compress ( plain.data ( ), static_cast < uint32_t > ( plain.count ( ) ), packed );
		unpacked.resize_raw ( plain.size ( ) );

		bool lz4_ok = packed.count ( ) < plain.count ( ) && lz4_block ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), unpacked.data ( ), static_cast < uint64_t > ( unpacked.count ( ) ) );

		for ( int32_t i = 0; lz4_ok && i < plain.count ( ); i++ )
			lz4_ok = plain [ static_cast < size_t > ( i ) ] == unpacked [ static_cast < size_t > ( i ) ];

		verify ( lz4_ok, L"the LZ4 compressor output decompresses to the input and is smaller" );

		double parsed = 0.0;
		base::writer shortest;

		kv3_real_text ( 0.1, false, shortest );
		verify ( base::same_text ( shortest.text ( ), L"0.1" ) && kv3_parse_real ( L"0.30000001192092893", 19, parsed ) && parsed == 0.30000001192092893, L"reals print in their shortest exact form and long decimals parse exactly" );

		const float widened [ 6 ] = { 0.052f, 0.045f, 0.425f, 0.2f, 0.351f, 44.6907f };
		bool widened_ok = true;
		base::writer widened_note;

		for ( float value : widened ) {

			base::writer printed;
			double back = 0.0;

			kv3_real_text ( static_cast < double > ( value ), false, printed );

			if ( !kv3_parse_real ( printed.text ( ), printed.size ( ), back ) || back != static_cast < double > ( value ) ) {

				widened_ok = false;
				widened_note.add ( printed.text ( ) ).add ( L" " );

			}

		}

		verify ( widened_ok, base::writer ( ).add ( L"widened floats print and parse back exactly " ).add ( widened_note.text ( ) ).text ( ) );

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