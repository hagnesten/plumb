#ifdef PLUMB_HARNESS

#include "plugins/vpk/harness/assets_test/assets_test.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "assets/writers/writers.h"
#include "assets/kv3/kv3.h"
#include "assets/meshopt/meshopt.h"
#include "assets/source2/source2.h"
#include "assets/vmdl/vmdl.h"
#include "assets/resource/resource.h"
#include "assets/texture/texture.h"
#include "assets/items/items.h"
#include "assets/anim/anim.h"
#include "assets/audio/vsnd/vsnd.h"
#include "assets/panorama/panorama.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/gltf/gltf.h"
#include "assets/particle_effect/particle_effect.h"
#include "assets/resource_writer/resource_writer.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/panorama/panorama.h"
#include "base/utf8/utf8.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "render/png/png.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"


bool harness::assets_mode ( plugin::host& owner ) {

	bind ( owner );


	const wchar_t* probe = argument ( L"--assets-probe" );
	const wchar_t* match = argument ( L"--assets-match" );
	const wchar_t* probe_out = argument ( L"--assets-out" );

	const wchar_t* model = argument ( L"--vmdl-dump" );
	const wchar_t* model_out = argument ( L"--vmdl-out" );

	const wchar_t* round_archive = argument ( L"--particle-roundtrip" );
	const wchar_t* round_out = argument ( L"--particle-out" );

	if ( round_archive && round_out ) {

		base::list < char > report;
		platform::mapping map;
		assets::asset_archive archive;
		int32_t checked = 0;
		int32_t same = 0;
		int32_t cloned = 0;
		int32_t binary_same = 0;
		bool binary_dumped = false;
		int32_t text_same = 0;
		int32_t found_texts = 0;
		int64_t original_bytes = 0;
		int64_t written_bytes = 0;

		if ( platform::map_file ( round_archive, false, map ) && assets::open_archive_view ( map.data, map.size, L"roundtrip", archive ) ) {

			map_archive_parts ( round_archive, archive );

			for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

				const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
				base::list < uint8_t > bytes;
				assets::particle_system system;

				if ( !assets::ends_with_folded ( entry.path.get ( ), L".vpcf_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), system ) )
					continue;

				assets::kv3_tree tree;
				assets::kv3_tree copy;
				assets::kv3_document rebuilt;
				assets::kv3_document again;
				base::list < wchar_t > original;
				base::list < wchar_t > after;
				base::list < wchar_t > through;

				assets::kv3_text ( system.document, 0, 0, original );
				assets::tree_from_document ( system.document, tree );
				assets::tree_to_document ( tree, rebuilt );
				assets::kv3_text ( rebuilt, 0, 0, after );
				assets::tree_clone ( tree, tree.root, copy, -1, -1 );
				assets::tree_to_document ( copy, again );
				assets::kv3_text ( again, 0, 0, through );
				checked++;

				bool equal = original.count ( ) == after.count ( );
				bool clone_equal = original.count ( ) == through.count ( );

				for ( int32_t k = 0; equal && k < original.count ( ); k++ )
					equal = original [ static_cast < size_t > ( k ) ] == after [ static_cast < size_t > ( k ) ];

				for ( int32_t k = 0; clone_equal && k < original.count ( ); k++ )
					clone_equal = original [ static_cast < size_t > ( k ) ] == through [ static_cast < size_t > ( k ) ];

				same += equal ? 1 : 0;
				cloned += clone_equal ? 1 : 0;

				if ( !equal || !clone_equal )
					append ( report, base::writer ( ).add ( L"DIFFERS " ).add ( entry.path.get ( ) ) );

				const wchar_t* find = harness::argument ( L"--particle-find" );

				if ( find && found_texts < 3 ) {

					base::list < char > text;

					assets::kv3_write_text ( tree, text );

					bool hit = false;
					int32_t length = static_cast < int32_t > ( base::text_length ( find ) );

					for ( int32_t k = 0; !hit && k + length <= text.count ( ); k++ ) {

						hit = true;

						for ( int32_t m = 0; hit && m < length; m++ )
							hit = text [ static_cast < size_t > ( k + m ) ] == static_cast < char > ( find [ m ] );

					}

					if ( hit ) {

						found_texts++;
						append ( report, base::writer ( ).add ( L"TEXT " ).add ( entry.path.get ( ) ) );

						for ( char letter : text )
							report.push ( letter );

						report.push ( '\n' );

					}

				}

				base::list < uint8_t > kv3;
				base::list < uint8_t > resource;
				assets::particle_system reloaded;
				assets::kv3_tree back;
				base::writer binary_where;

				assets::kv3_write_binary ( tree, harness::argument ( L"--kv3-plain" ) == nullptr, kv3 );
				assets::build_particle_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), kv3, resource );

				bool binary_loaded = assets::load_particle_system ( resource.data ( ), static_cast < uint64_t > ( resource.count ( ) ), reloaded ) && assets::tree_from_document ( reloaded.document, back );

				if ( !binary_loaded )
					binary_where.add ( L"does not load, KV3 error type " ).number ( reloaded.document.error_type ).add ( L" at " ).number ( reloaded.document.error_at );

				bool binary_ok = binary_loaded && assets::kv3_trees_equal ( tree, tree.root, back, back.root, true, binary_where );

				binary_same += binary_ok ? 1 : 0;
				original_bytes += bytes.count ( );
				written_bytes += resource.count ( );

				if ( !binary_ok )
					append ( report, base::writer ( ).add ( L"BINARY " ).add ( entry.path.get ( ) ).add ( L" " ).add ( binary_where.text ( ) ) );

				if ( !binary_ok && binary_loaded && harness::argument ( L"--kv3-diff" ) && !binary_dumped ) {

					base::list < char > left_text;
					base::list < char > right_text;

					binary_dumped = true;
					assets::kv3_write_text ( tree, left_text );
					assets::kv3_write_text ( back, right_text );

					int32_t line = 0;
					int32_t start = 0;

					for ( int32_t i = 0; i < left_text.count ( ) && i < right_text.count ( ); i++ ) {

						if ( left_text [ static_cast < size_t > ( i ) ] != right_text [ static_cast < size_t > ( i ) ] ) {

							int32_t from = start;

							for ( int32_t back_lines = 0; back_lines < 6 && from > 0; ) {

								from--;
								back_lines += left_text [ static_cast < size_t > ( from ) ] == '\n' ? 1 : 0;

							}

							for ( int32_t k = from; k < i + 200 && k < left_text.count ( ); k++ )
								report.push ( left_text [ static_cast < size_t > ( k ) ] );

							append ( report, base::writer ( ).add ( L"\n---- reloaded" ) );

							for ( int32_t k = from; k < i + 200 && k < right_text.count ( ); k++ )
								report.push ( right_text [ static_cast < size_t > ( k ) ] );

							append ( report, base::writer ( ).add ( L"\n----" ) );

							break;

						}

						if ( left_text [ static_cast < size_t > ( i ) ] == '\n' ) {

							line++;
							start = i + 1;

						}

					}

				}

				base::list < char > source;
				assets::kv3_tree parsed;
				base::text problem;
				base::writer text_where;

				assets::kv3_write_text ( tree, source );

				bool text_ok = assets::kv3_read_text ( reinterpret_cast < const uint8_t* > ( source.data ( ) ), static_cast < uint64_t > ( source.count ( ) ), parsed, problem ) && assets::kv3_trees_equal ( tree, tree.root, parsed, parsed.root, false, text_where );

				text_same += text_ok ? 1 : 0;

				if ( !text_ok )
					append ( report, base::writer ( ).add ( L"TEXT " ).add ( entry.path.get ( ) ).add ( L" " ).add ( problem.get ( ) ).add ( L" " ).add ( text_where.text ( ) ) );

			}

			assets::release_archive ( archive );

		}

		append ( report, base::writer ( ).add ( L"systems " ).number ( checked ).add ( L" round trip identical " ).number ( same ).add ( L" clone identical " ).number ( cloned ).add ( L" vpcf_c reload identical " ).number ( binary_same ).add ( L" vpcf reload identical " ).number ( text_same ).add ( L" bytes original " ).number ( original_bytes ).add ( L" written " ).number ( written_bytes ) );
		write_text ( round_out, report );

		return true;

	}

	const wchar_t* gltf_file = argument ( L"--gltf-check" );
	const wchar_t* gltf_out = argument ( L"--gltf-out" );

	if ( gltf_file && gltf_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::gltf_summary summary;
		base::text problem;

		files::read_limited ( gltf_file, raw, 1ll << 31 );

		bool ok = raw.count ( ) > 1 && assets::read_glb_summary ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), static_cast < uint64_t > ( raw.count ( ) - 1 ), summary, problem );

		append ( report, base::writer ( ).add ( ok ? L"ok" : L"FAIL " ).add ( problem.get ( ) ? problem.get ( ) : L"" ).add ( L" meshes " ).number ( summary.meshes ).add ( L" primitives " ).number ( summary.primitives ).add ( L" vertices " ).number ( summary.vertices ).add ( L" nodes " ).number ( summary.nodes ).add ( L" joints " ).number ( summary.joints ).add ( L" animations " ).number ( summary.animations ).add ( L" materials " ).number ( summary.materials ).add ( L" images " ).number ( summary.images ).add ( L" accessors " ).number ( summary.accessors ).add ( L" binary " ).number ( static_cast < int64_t > ( summary.binary ) ) );
		write_text ( gltf_out, report );

		return true;

	}

	const wchar_t* particle_file = argument ( L"--particle-dump" );
	const wchar_t* particle_archive = argument ( L"--particle-survey" );
	const wchar_t* particle_out = argument ( L"--particle-out" );

	if ( ( particle_file || particle_archive ) && particle_out ) {

		base::list < char > report;
		base::list < base::text > names;
		base::list < int32_t > counts;
		base::list < int32_t > handled;
		int32_t frames = static_cast < int32_t > ( number_argument ( L"--particle-frames", 120 ) );
		int32_t systems = 0;
		int32_t failed = 0;
		int32_t lively = 0;
		base::list < base::text > dead_names;

		auto study = [ & ] ( const uint8_t* bytes, uint64_t length, const wchar_t* label, bool verbose ) {

			assets::particle_scene scene;
			assets::particle_entry& entry = scene.entries.emplace ( );

			if ( !assets::load_particle_system ( bytes, length, entry.system ) ) {

				failed++;

				if ( verbose )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( label ) );

				return;

			}

			systems++;

			const assets::kv3_document& document = entry.system.document;

			const wchar_t* keys [ 5 ] = { assets::particle_section_keys [ 0 ], assets::particle_section_keys [ 1 ], assets::particle_section_keys [ 2 ], assets::particle_section_keys [ 3 ], L"m_PreEmissionOperators" };

			for ( int32_t s = 0; s < 5; s++ ) {

				int32_t section = assets::kv3_child ( document, 0, keys [ s ] );

				for ( int32_t i = 0; section >= 0 && i < assets::kv3_count ( document, section ); i++ ) {

					const wchar_t* name = assets::kv3_string ( document, assets::kv3_element ( document, section, i ), L"_class" );
					bool known = s == 3 ? ( base::same_text ( name, L"C_OP_RenderSprites" ) || base::same_text ( name, L"C_OP_RenderTrails" ) || base::same_text ( name, L"C_OP_RenderRopes" ) || base::same_text ( name, L"C_OP_RenderDeferredLight" ) || base::same_text ( name, L"C_OP_RenderOmni2Light" ) || base::same_text ( name, L"C_OP_RenderStandardLight" ) || base::same_text ( name, L"C_OP_RenderProjected" ) || base::same_text ( name, L"C_OP_RenderLights" ) || base::same_text ( name, L"C_OP_RenderModels" ) || base::same_text ( name, L"C_OP_RenderCables" ) ) : assets::particle_class_kind ( name ) != assets::particle_kind::UNKNOWN;
					int32_t found = -1;

					for ( int32_t k = 0; k < names.count ( ) && found < 0; k++ )
						found = base::same_text ( names [ static_cast < size_t > ( k ) ].get ( ), name ) ? k : -1;

					if ( found < 0 ) {

						names.push ( base::text ( name ) );
						counts.push ( 0 );
						handled.push ( known ? 1 : 0 );
						found = names.count ( ) - 1;

					}

					counts [ static_cast < size_t > ( found ) ]++;

				}

			}

			assets::apply_preview_controls ( scene );
			assets::reset_particle_scene ( scene );

			int32_t peak = 0;
			base::writer timeline;

			for ( int32_t f = 1; f <= frames; f++ ) {

				assets::step_particle_scene ( scene, assets::particle_step );

				int32_t live = assets::live_particles ( scene );

				peak = base::max ( peak, live );

				if ( verbose && ( f % 15 == 0 ) )
					timeline.add ( L" " ).number ( live );

			}

			lively += peak > 0 ? 1 : 0;

			if ( peak == 0 && !verbose ) {

				base::writer line;

				line.add ( label );

				for ( int32_t s = 0; s < 3; s++ ) {

					int32_t section = assets::kv3_child ( document, 0, assets::particle_section_keys [ s ] );

					for ( int32_t i = 0; section >= 0 && i < assets::kv3_count ( document, section ); i++ )
						line.add ( L" " ).add ( assets::kv3_string ( document, assets::kv3_element ( document, section, i ), L"_class" ) );

				}

				uint32_t spawned = 0;

				for ( const assets::particle_instance& instance : scene.instances )
					spawned += instance.next_id;

				line.add ( L" | spawned " ).number ( static_cast < int64_t > ( spawned ) );

				base::list < assets::particle_op >* lists [ 2 ] = { &entry.system.initializers, &entry.system.operators };

				for ( base::list < assets::particle_op >* list : lists ) {

					for ( int32_t k = 0; k < list->count ( ); k++ ) {

						assets::particle_kind kept = ( *list ) [ static_cast < size_t > ( k ) ].kind;

						if ( kept == assets::particle_kind::UNKNOWN || kept == assets::particle_kind::NOTHING )
							continue;

						( *list ) [ static_cast < size_t > ( k ) ].kind = assets::particle_kind::NOTHING;
						assets::reset_particle_scene ( scene );

						int32_t revived = 0;

						for ( int32_t f = 1; f <= frames; f++ ) {

							assets::step_particle_scene ( scene, assets::particle_step );
							revived = base::max ( revived, assets::live_particles ( scene ) );

						}

						( *list ) [ static_cast < size_t > ( k ) ].kind = kept;

						if ( revived > 0 )
							line.add ( L" | revived without " ).add ( assets::kv3_string ( document, ( *list ) [ static_cast < size_t > ( k ) ].node, L"_class" ) );

					}

				}

				dead_names.push ( base::text ( line.text ( ) ) );

			}

			if ( verbose ) {

				append ( report, base::writer ( ).add ( L"ok " ).add ( label ).add ( L" emitters " ).number ( entry.system.emitters.count ( ) ).add ( L" initializers " ).number ( entry.system.initializers.count ( ) ).add ( L" operators " ).number ( entry.system.operators.count ( ) ).add ( L" renderers " ).number ( entry.system.renderers.count ( ) ).add ( L" children " ).number ( entry.system.children.count ( ) ).add ( L" unsupported " ).number ( entry.system.unsupported ).add ( L" max " ).number ( entry.system.max_particles ) );
				append ( report, base::writer ( ).add ( L"live every 15 frames:" ).add ( timeline.text ( ) ).add ( L" peak " ).number ( peak ) );

				base::list < float > vertices;
				base::list < int32_t > batches;
				const float right [ 3 ] = { 1.0f, 0.0f, 0.0f };
				const float up [ 3 ] = { 0.0f, 1.0f, 0.0f };
				const float forward [ 3 ] = { 0.0f, 0.0f, 1.0f };

				assets::particle_quads ( scene, right, up, forward, vertices, batches );
				append ( report, base::writer ( ).add ( L"quads " ).number ( vertices.count ( ) / assets::particle_vertex_floats / 6 ).add ( L" batches " ).number ( batches.count ( ) / assets::particle_batch_ints ) );

				for ( const assets::particle_renderer& renderer : entry.system.renderers )
					append ( report, base::writer ( ).add ( L"renderer " ).number ( static_cast < int32_t > ( renderer.draw ) ).add ( L" blend " ).number ( static_cast < int32_t > ( renderer.blend ) ).add ( L" texture " ).add ( renderer.texture.get ( ) ) );

				for ( const assets::particle_child& child : entry.system.children )
					append ( report, base::writer ( ).add ( L"child " ).add ( child.path.get ( ) ).add ( L" delay " ).fixed ( child.delay, 2 ) );

			}

		};

		if ( particle_file ) {

			base::list < char > raw;

			files::read_limited ( particle_file, raw, 1ll << 30 );
			study ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), raw.count ( ) > 1 ? static_cast < uint64_t > ( raw.count ( ) - 1 ) : 0, particle_file, true );

		} else {

			platform::mapping map;
			assets::asset_archive archive;

			if ( platform::map_file ( particle_archive, false, map ) && assets::open_archive_view ( map.data, map.size, L"survey", archive ) ) {

				map_archive_parts ( particle_archive, archive );

				for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

					const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
					base::list < uint8_t > bytes;

					if ( !assets::ends_with_folded ( entry.path.get ( ), L".vpcf_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) )
						continue;

					study ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), entry.path.get ( ), false );

				}

				assets::release_archive ( archive );

			}

			append ( report, base::writer ( ).add ( L"systems " ).number ( systems ).add ( L" failed " ).number ( failed ).add ( L" with live particles " ).number ( lively ) );

			for ( int32_t k = 0; k < names.count ( ); k++ )
				append ( report, base::writer ( ).add ( handled [ static_cast < size_t > ( k ) ] ? L"  handled " : L"  missing " ).number ( counts [ static_cast < size_t > ( k ) ] ).add ( L" " ).add ( names [ static_cast < size_t > ( k ) ].get ( ) ) );

			for ( const base::text& name : dead_names )
				append ( report, base::writer ( ).add ( L"  no particles " ).add ( name.get ( ) ) );

		}

		write_text ( particle_out, report );

		return true;

	}

	const wchar_t* source = argument ( L"--source-dump" );
	const wchar_t* source_out = argument ( L"--source-out" );

	if ( source && source_out ) {

		base::list < char > raw;
		base::list < wchar_t > text;
		base::list < char > utf8;
		assets::source_kind kind = assets::source_kind::NONE;

		files::read_limited ( source, raw, 1ll << 30 );

		const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t length = raw.count ( ) > 1 ? static_cast < uint64_t > ( raw.count ( ) - 1 ) : 0;
		const wchar_t* name = argument ( L"--source-path" ) ? argument ( L"--source-path" ) : source;
		bool ok = assets::panorama_source ( bytes, length, name, kind, text );

		if ( !ok ) {

			ok = assets::keyvalues_source ( bytes, length, text );
			kind = assets::source_kind::KEYVALUES;

		}

		text.push ( 0 );
		utf8.resize ( static_cast < size_t > ( text.count ( ) ) * 4 + 64 );

		int32_t written = base::utf8_from_wide ( text.data ( ), text.count ( ) - 1, utf8.data ( ), utf8.count ( ) );
		base::list < char > report;

		append ( report, base::writer ( ).add ( ok ? L"ok " : L"FAIL " ).add ( assets::source_kind_name ( kind ) ).add ( L" characters " ).number ( text.count ( ) - 1 ) );

		for ( int32_t i = 0; i < written; i++ )
			report.push ( utf8 [ static_cast < size_t > ( i ) ] );

		write_text ( source_out, report );

		return true;

	}

	const wchar_t* sound = argument ( L"--sound-dump" );
	const wchar_t* sound_out = argument ( L"--sound-out" );

	if ( sound && sound_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::vsnd_info info;
		assets::sound_pcm pcm;

		files::read_limited ( sound, raw, 1ll << 30 );

		const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t length = raw.count ( ) > 1 ? static_cast < uint64_t > ( raw.count ( ) - 1 ) : 0;
		bool parsed = length > 0 && assets::read_vsnd ( bytes, length, info );
		double started = base::seconds ( );
		bool decoded = parsed && assets::decode_vsnd ( bytes, length, info, pcm );
		double seconds = base::seconds ( ) - started;
		int64_t peak = 0;
		double energy = 0.0;

		for ( int16_t sample : pcm.samples ) {

			int64_t magnitude = sample < 0 ? -static_cast < int64_t > ( sample ) : sample;

			peak = base::max ( peak, magnitude );
			energy += static_cast < double > ( sample ) * static_cast < double > ( sample );

		}

		double rms = pcm.samples.empty ( ) ? 0.0 : math::sqrt ( energy / static_cast < double > ( pcm.samples.count ( ) ) );

		append ( report, base::writer ( ).add ( parsed ? L"ok " : L"FAIL " ).add ( assets::vsnd_format_name ( info.format ) ).add ( L" container " ).add ( info.container.get ( ) ? info.container.get ( ) : L"-" ).add ( L" rate " ).number ( info.rate ).add ( L" channels " ).number ( info.channels ).add ( L" samples " ).number ( info.sample_count ).add ( L" duration " ).fixed ( info.duration, 3 ).add ( L" payload " ).number ( static_cast < int64_t > ( info.payload_size ) ) );
		append ( report, base::writer ( ).add ( decoded ? L"decoded " : L"FAIL decode " ).add ( L"rate " ).number ( pcm.rate ).add ( L" channels " ).number ( pcm.channels ).add ( L" frames " ).number ( assets::sound_frames ( pcm ) ).add ( L" peak " ).number ( peak ).add ( L" rms " ).fixed ( rms, 1 ).add ( L" ms " ).fixed ( seconds * 1000.0, 1 ) );

		if ( decoded && argument ( L"--sound-wav" ) ) {

			base::list < uint8_t > wav;

			assets::build_wav ( pcm, wav );
			files::write ( argument ( L"--sound-wav" ), reinterpret_cast < const char* > ( wav.data ( ) ), static_cast < int32_t > ( wav.count ( ) ) );

		}

		write_text ( sound_out, report );

		return true;

	}

	if ( model && model_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::model_mesh loaded;
		base::text problem;

		files::read_limited ( model, raw, 1ll << 30 );

		bool ok = raw.count ( ) > 1 && assets::load_vmdl ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), static_cast < uint64_t > ( raw.count ( ) - 1 ), loaded, problem );

		append ( report, base::writer ( ).add ( ok ? L"ok " : L"FAIL " ).add ( problem.get ( ) ).add ( L" mesh " ).add ( loaded.name.get ( ) ).add ( L" vertices " ).number ( loaded.vertices.count ( ) ).add ( L" indices " ).number ( loaded.indices.count ( ) ).add ( L" parts " ).number ( loaded.parts.count ( ) ) );
		append ( report, base::writer ( ).add ( L"bounds " ).fixed ( loaded.low [ 0 ], 2 ).add ( L" " ).fixed ( loaded.low [ 1 ], 2 ).add ( L" " ).fixed ( loaded.low [ 2 ], 2 ).add ( L" to " ).fixed ( loaded.high [ 0 ], 2 ).add ( L" " ).fixed ( loaded.high [ 1 ], 2 ).add ( L" " ).fixed ( loaded.high [ 2 ], 2 ) );

		uint64_t control_at = 0;
		uint64_t control_size = 0;
		assets::kv3_document control;

		if ( raw.count ( ) > 1 && assets::find_resource_block ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), static_cast < uint64_t > ( raw.count ( ) - 1 ), "CTRL", control_at, control_size ) && assets::parse_kv3 ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ) + control_at, control_size, control ) ) {

			int32_t first = assets::kv3_element ( control, assets::kv3_child ( control, 0, L"embedded_meshes" ), 0 );
			int32_t buffers = assets::kv3_child ( control, first, L"m_vertexBuffers" );
			base::writer keys;

			keys.add ( L"embedded mesh keys:" );

			for ( int32_t k = 0; first >= 0 && k < assets::kv3_count ( control, first ); k++ ) {

				int32_t child = assets::kv3_element ( control, first, k );

				keys.add ( L" " ).add ( assets::kv3_key ( control, child ) ).add ( L"=" ).number ( assets::kv3_integer ( control, child, nullptr, -1 ) );

			}

			append ( report, keys );

			for ( int32_t k = 0; k < assets::kv3_count ( control, buffers ); k++ ) {

				int32_t buffer = assets::kv3_element ( control, buffers, k );
				int32_t fields = assets::kv3_child ( control, buffer, L"m_inputLayoutFields" );
				base::writer line;

				line.add ( L"vertex buffer " ).number ( k ).add ( L" block " ).number ( assets::kv3_integer ( control, buffer, L"m_nBlockIndex", -1 ) ).add ( L" count " ).number ( assets::kv3_integer ( control, buffer, L"m_nElementCount", -1 ) ).add ( L" stride " ).number ( assets::kv3_integer ( control, buffer, L"m_nElementSizeInBytes", -1 ) ).add ( L":" );

				for ( int32_t f = 0; f < assets::kv3_count ( control, fields ); f++ ) {

					int32_t field = assets::kv3_element ( control, fields, f );

					line.add ( L" " ).add ( assets::kv3_string ( control, field, L"m_pSemanticName" ) ).number ( assets::kv3_integer ( control, field, L"m_nSemanticIndex", 0 ) ).add ( L"=" ).number ( assets::kv3_integer ( control, field, L"m_Format", 0 ) ).add ( L"@" ).number ( assets::kv3_integer ( control, field, L"m_nOffset", -1 ) );

				}

				append ( report, line );

			}

		}

		append ( report, base::writer ( ).add ( L"meshes " ).number ( loaded.mesh_names.count ( ) ).add ( L" lods " ).number ( loaded.lod_count ).add ( L" groups " ).number ( loaded.mesh_groups.count ( ) ).add ( L" material groups " ).number ( loaded.material_groups.count ( ) ).add ( L" bones " ).number ( loaded.bones.count ( ) ).add ( L" skinned " ).number ( loaded.skinned ? 1 : 0 ).add ( L" default groups " ).hex ( loaded.default_groups, 0 ) );

		for ( const base::text& group : loaded.mesh_groups )
			append ( report, base::writer ( ).add ( L"group " ).add ( group.get ( ) ) );

		for ( const assets::material_group& group : loaded.material_groups )
			append ( report, base::writer ( ).add ( L"skin " ).add ( group.name.get ( ) ).add ( L" " ).number ( group.materials.count ( ) ) );

		for ( int32_t b = 0; b < loaded.bones.count ( ) && b < 6; b++ )
			append ( report, base::writer ( ).add ( L"bone " ).add ( loaded.bones [ static_cast < size_t > ( b ) ].name.get ( ) ).add ( L" parent " ).number ( loaded.bones [ static_cast < size_t > ( b ) ].parent ).add ( L" at " ).fixed ( loaded.bones [ static_cast < size_t > ( b ) ].world [ 12 ], 2 ).add ( L" " ).fixed ( loaded.bones [ static_cast < size_t > ( b ) ].world [ 13 ], 2 ).add ( L" " ).fixed ( loaded.bones [ static_cast < size_t > ( b ) ].world [ 14 ], 2 ) );

		for ( const assets::model_part& part : loaded.parts )
			append ( report, base::writer ( ).add ( L"part " ).number ( part.first_index ).add ( L" +" ).number ( part.index_count ).add ( L" mesh " ).number ( part.mesh ).add ( L" lods " ).hex ( part.lod_mask, 0 ).add ( L" groups " ).hex ( part.group_mask, 0 ).add ( L" " ).add ( part.material.get ( ) ) );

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

	const wchar_t* anim_path = argument ( L"--anim-dump" );
	const wchar_t* anim_out = argument ( L"--anim-out" );

	if ( anim_path && anim_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::model_mesh model;
		assets::anim_set set;
		base::text problem;

		files::read_limited ( anim_path, raw, 1ll << 30 );

		const uint8_t* data = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t size = static_cast < uint64_t > ( raw.count ( ) > 0 ? raw.count ( ) - 1 : 0 );
		bool ok = assets::load_vmdl ( data, size, model, problem ) && assets::load_animations ( data, size, model, set );
		int32_t filled = 0;

		for ( const assets::anim_segment& segment : set.segments )
			filled += segment.container.empty ( ) ? 0 : 1;

		append ( report, base::writer ( ).add ( ok ? L"ok" : L"FAIL" ).add ( L" clips " ).number ( set.clips.count ( ) ).add ( L" segments " ).number ( set.segments.count ( ) ).add ( L" with data " ).number ( filled ).add ( L" channels " ).number ( set.channels.count ( ) ).add ( L" decoders " ).number ( set.decoders.count ( ) ) );

		for ( const assets::anim_clip& clip : set.clips ) {

			base::list < assets::bone_pose > pose;
			base::list < float > world;
			float largest = 0.0f;

			assets::sample_clip ( set, clip, clip.frames / 2, model, pose );
			assets::pose_matrices ( model, pose, world );

			for ( int32_t b = 0; b < model.bones.count ( ); b++ ) {

				for ( int32_t k = 0; k < 3; k++ )
					largest = base::max ( largest, math::abs ( world [ static_cast < size_t > ( b ) * 16 + 12 + k ] - model.bones [ static_cast < size_t > ( b ) ].world [ 12 + k ] ) );

			}

			append ( report, base::writer ( ).add ( L"clip " ).add ( clip.name.get ( ) ).add ( L" frames " ).number ( clip.frames ).add ( L" fps " ).fixed ( clip.fps, 1 ).add ( L" blocks " ).number ( clip.blocks.count ( ) ).add ( clip.looping ? L" looping" : L"" ).add ( clip.delta ? L" delta" : L"" ).add ( L" largest bone move " ).fixed ( largest, 2 ) );

		}

		write_text ( anim_out, report );

		return true;

	}

	const wchar_t* weapons_archive = argument ( L"--weapons-test" );
	const wchar_t* weapons_out = argument ( L"--weapons-out" );

	if ( weapons_archive && weapons_out ) {

		base::list < char > report;
		platform::mapping map;
		assets::asset_archive archive;
		assets::item_catalog catalog;
		base::list < int32_t > paints;
		int32_t weapons = 0;
		int32_t models_ok = 0;
		int32_t kits_total = 0;
		int32_t kits_ok = 0;
		int32_t kits_failed = 0;
		int32_t solid = 0;

		if ( !platform::map_file ( weapons_archive, false, map ) || !assets::open_archive_view ( map.data, map.size, L"weapons", archive ) ) {

			append ( report, base::writer ( ).add ( L"FAIL open" ) );
			write_text ( weapons_out, report );

			return true;

		}

		map_archive_parts ( weapons_archive, archive );

		auto find = [ & ] ( const base::list < int32_t >* within, const wchar_t* path ) {

			int32_t count = within ? within->count ( ) : archive.entries.count ( );

			for ( int32_t k = 0; k < count; k++ ) {

				int32_t index = within ? ( *within ) [ static_cast < size_t > ( k ) ] : k;

				if ( !base::compare_folded ( archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), path ) )
					return index;

			}

			return -1;

		};

		base::list < int32_t > composites;

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			if ( base::contains_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L"customization" ) )
				paints.push ( i );

			if ( base::ends_with_folded ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L".vcompmat_c" ) )
				composites.push ( i );

		}

		base::list < uint8_t > items_bytes;
		base::list < uint8_t > english_bytes;
		int32_t items = find ( nullptr, L"scripts/items/items_game.txt" );
		int32_t english = find ( nullptr, L"resource/csgo_english.txt" );

		if ( items >= 0 )
			assets::extract_asset ( archive, items, items_bytes );

		if ( english >= 0 )
			assets::extract_asset ( archive, english, english_bytes );

		assets::load_catalog ( items_bytes.data ( ), static_cast < uint64_t > ( items_bytes.count ( ) ), english_bytes.data ( ), static_cast < uint64_t > ( english_bytes.count ( ) ), catalog );
		append ( report, base::writer ( ).add ( L"catalog kits " ).number ( catalog.kits.count ( ) ).add ( L" models " ).number ( catalog.model_paths.count ( ) ) );

		for ( int32_t m = 0; m < catalog.model_paths.count ( ); m++ ) {

			const wchar_t* model_path = catalog.model_paths [ static_cast < size_t > ( m ) ].get ( );
			const wchar_t* weapon = assets::catalog_weapon_for_model ( catalog, model_path );
			base::writer compiled;

			if ( !weapon || !base::ends_with_folded ( model_path, L".vmdl" ) )
				continue;

			compiled.add ( model_path ).add ( L"_c" );

			int32_t entry = find ( nullptr, compiled.text ( ) );
			base::list < uint8_t > bytes;
			assets::model_mesh mesh;
			base::text problem;
			bool loaded = entry >= 0 && assets::extract_asset ( archive, entry, bytes ) && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem );
			base::list < int32_t > kits;
			int32_t weapon_ok = 0;
			base::writer failures;

			weapons++;
			models_ok += loaded ? 1 : 0;
			assets::catalog_kits_for_weapon ( catalog, weapon, kits );

			for ( int32_t kit : kits ) {

				const assets::paint_kit& item = catalog.kits [ static_cast < size_t > ( kit ) ];
				base::writer material_path;
				base::list < uint8_t > material;
				base::list < uint8_t > texture_bytes;
				base::text texture;
				assets::vtex_layout layout;
				assets::texture_image image;
				base::text texture_problem;

				material_path.add ( L"materials/models/weapons/customization/paints/vmats/" ).add ( item.name.get ( ) ).add ( L".vmat_c" );
				kits_total++;

				int32_t material_entry = find ( &paints, material_path.text ( ) );
				base::writer leaf;

				leaf.add ( L"/" ).add ( item.name.get ( ) ).add ( L".vcompmat_c" );

				for ( int32_t k = 0; material_entry < 0 && k < composites.count ( ); k++ )
					if ( base::ends_with_folded ( archive.entries [ static_cast < size_t > ( composites [ static_cast < size_t > ( k ) ] ) ].path.get ( ), leaf.text ( ) ) )
						material_entry = composites [ static_cast < size_t > ( k ) ];
				bool extracted = material_entry >= 0 && assets::extract_asset ( archive, material_entry, material );
				bool ok = extracted && assets::material_texture ( material.data ( ), static_cast < uint64_t > ( material.count ( ) ), texture );

				if ( extracted && !ok && base::ends_with_folded ( archive.entries [ static_cast < size_t > ( material_entry ) ].path.get ( ), L".vcompmat_c" ) ) {

					solid++;
					weapon_ok++;

					continue;

				}

				int32_t texture_entry = ok ? find ( nullptr, texture.get ( ) ) : -1;

				ok = ok && texture_entry >= 0 && assets::extract_asset ( archive, texture_entry, texture_bytes ) && assets::read_vtex_layout ( texture_bytes.data ( ), static_cast < uint64_t > ( texture_bytes.count ( ) ), layout );

				int32_t mip = 0;

				while ( ok && mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > 256 )
					mip++;

				ok = ok && assets::decode_vtex_image ( texture_bytes.data ( ), static_cast < uint64_t > ( texture_bytes.count ( ) ), layout, mip, 0, image, texture_problem ) && image.width > 0;

				if ( ok )
					weapon_ok++;
				else if ( failures.size ( ) < 600 )
					failures.add ( L" " ).add ( item.name.get ( ) ).add ( material_entry < 0 ? L"(no vmat)" : ( texture_entry < 0 ? L"(no texture)" : L"(decode " ) ).add ( material_entry >= 0 && texture_entry >= 0 ? texture.get ( ) : L"" ).add ( material_entry >= 0 && texture_entry >= 0 ? L" " : L"" ).add ( material_entry >= 0 && texture_entry >= 0 ? texture_problem.get ( ) : L"" ).add ( material_entry >= 0 && texture_entry >= 0 ? L")" : L"" );

			}

			kits_ok += weapon_ok;
			kits_failed += kits.count ( ) - weapon_ok;
			append ( report, base::writer ( ).add ( loaded ? L"ok   " : L"FAIL " ).add ( weapon ).add ( L" " ).add ( model_path ).add ( L" vertices " ).number ( mesh.vertices.count ( ) ).add ( L" skins " ).number ( weapon_ok ).add ( L"/" ).number ( kits.count ( ) ).add ( loaded ? L"" : L" " ).add ( loaded ? L"" : problem.get ( ) ) );

			if ( failures.size ( ) )
				append ( report, base::writer ( ).add ( L"  skin failures:" ).add ( failures.text ( ) ) );

		}

		append ( report, base::writer ( ).add ( L"weapons " ).number ( weapons ).add ( L" models ok " ).number ( models_ok ).add ( L" skins ok " ).number ( kits_ok ).add ( L" of " ).number ( kits_total ).add ( L" (" ).number ( solid ).add ( L" solid color, no pattern texture) failed " ).number ( kits_failed ) );
		write_text ( weapons_out, report );

		return true;

	}

	const wchar_t* items_path = argument ( L"--items-dump" );
	const wchar_t* items_out = argument ( L"--items-out" );

	if ( items_path && items_out ) {

		base::list < char > items_raw;
		base::list < char > english_raw;
		base::list < char > report;
		assets::item_catalog catalog;
		const wchar_t* english_path = argument ( L"--items-english" );
		const wchar_t* model_path = argument ( L"--items-model" );

		files::read_limited ( items_path, items_raw, 1ll << 30 );

		if ( english_path )
			files::read_limited ( english_path, english_raw, 1ll << 30 );

		bool ok = assets::load_catalog ( reinterpret_cast < const uint8_t* > ( items_raw.data ( ) ), static_cast < uint64_t > ( items_raw.count ( ) > 0 ? items_raw.count ( ) - 1 : 0 ), reinterpret_cast < const uint8_t* > ( english_raw.data ( ) ), static_cast < uint64_t > ( english_raw.count ( ) > 0 ? english_raw.count ( ) - 1 : 0 ), catalog );
		const wchar_t* weapon = model_path ? assets::catalog_weapon_for_model ( catalog, model_path ) : nullptr;
		base::list < int32_t > kits;

		append ( report, base::writer ( ).add ( ok ? L"ok" : L"FAIL" ).add ( L" kits " ).number ( catalog.kits.count ( ) ).add ( L" pairs " ).number ( catalog.pair_kits.count ( ) ).add ( L" models " ).number ( catalog.model_paths.count ( ) ).add ( L" tokens " ).number ( catalog.token_keys.count ( ) ).add ( L" weapon " ).add ( weapon ? weapon : L"-" ) );

		if ( weapon ) {

			assets::catalog_kits_for_weapon ( catalog, weapon, kits );

			for ( int32_t kit : kits ) {

				const assets::paint_kit& item = catalog.kits [ static_cast < size_t > ( kit ) ];

				append ( report, base::writer ( ).add ( item.name.get ( ) ).add ( L" | " ).add ( item.display.get ( ) ).add ( L" | " ).add ( item.rarity.get ( ) ).add ( L" | style " ).number ( item.style ) );

			}

		}

		write_text ( items_out, report );

		return true;

	}

	const wchar_t* texture_path = argument ( L"--texture-dump" );
	const wchar_t* texture_png = argument ( L"--texture-png" );

	if ( texture_path && texture_png ) {

		base::list < char > raw;
		base::list < char > report;
		assets::vtex_layout layout;
		assets::texture_image image;
		base::list < uint8_t > bgra;
		base::text problem;
		int32_t mip = static_cast < int32_t > ( number_argument ( L"--texture-mip", 0 ) );
		int32_t surface = static_cast < int32_t > ( number_argument ( L"--texture-surface", 0 ) );
		int32_t exposure = static_cast < int32_t > ( number_argument ( L"--texture-exposure", 0 ) );

		files::read_limited ( texture_path, raw, 1ll << 30 );

		const uint8_t* data = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t size = static_cast < uint64_t > ( raw.count ( ) > 0 ? raw.count ( ) - 1 : 0 );
		bool ok = assets::read_vtex_layout ( data, size, layout ) && assets::decode_vtex_image ( data, size, layout, mip, surface, image, problem );

		if ( ok ) {

			assets::texture_display ( image, static_cast < uint32_t > ( number_argument ( L"--texture-channels", 15 ) ), static_cast < float > ( exposure ), bgra );
			render::write_png ( texture_png, bgra.data ( ), image.width, image.height );

		}

		base::writer line;

		line.add ( ok ? L"ok " : L"FAIL " ).add ( problem.get ( ) ).add ( L" format " ).add ( assets::texture_format_name ( layout.info.format ) ).add ( L" " ).number ( image.width ).add ( L"x" ).number ( image.height ).add ( L" mips " ).number ( layout.info.mips ).add ( L" faces " ).number ( layout.faces ).add ( L" depth " ).number ( layout.depth ).add ( L" flags " ).hex ( layout.flags, 4 ).add ( L" hdr " ).number ( image.hdr ? 1 : 0 ).add ( L" ycocg " ).number ( layout.ycocg ? 1 : 0 ).add ( L" hemi " ).number ( layout.hemi_normal ? 1 : 0 ).add ( L" crop " ).number ( layout.crop_width ).add ( L"x" ).number ( layout.crop_height );
		append ( report, line );

		if ( argument ( L"--texture-out" ) )
			write_text ( argument ( L"--texture-out" ), report );

		return true;

	}

	const wchar_t* resource_path = argument ( L"--resource-dump" );
	const wchar_t* resource_out = argument ( L"--resource-out" );

	if ( resource_path && resource_out ) {

		base::list < char > raw;
		base::list < char > report;
		assets::resource_info info;

		files::read_limited ( resource_path, raw, 1ll << 30 );

		const uint8_t* data = reinterpret_cast < const uint8_t* > ( raw.data ( ) );
		uint64_t size = static_cast < uint64_t > ( raw.count ( ) > 0 ? raw.count ( ) - 1 : 0 );
		bool ok = assets::read_resource ( data, size, info );

		append ( report, base::writer ( ).add ( ok ? L"ok" : L"FAIL" ).add ( L" version " ).number ( info.version ).add ( L" blocks " ).number ( info.blocks.count ( ) ).add ( L" references " ).number ( info.references.count ( ) ) );

		for ( const assets::resource_block& block : info.blocks ) {

			base::writer line;
			assets::kv3_header header;

			line.add ( block.name ).add ( L" at " ).number ( static_cast < int64_t > ( block.offset ) ).add ( L" size " ).number ( static_cast < int64_t > ( block.size ) );

			if ( assets::read_kv3_header ( data + block.offset, block.size, header ) ) {

				assets::kv3_document document;
				bool parsed = assets::parse_kv3 ( data + block.offset, block.size, document );

				line.add ( L" kv3 v" ).number ( header.version ).add ( L" method " ).number ( header.compression ).add ( L" bytes " ).number ( header.bytes_one ).add ( L" shorts " ).number ( header.shorts_one ).add ( L" ints " ).number ( header.ints_one ).add ( L" doubles " ).number ( header.doubles_one ).add ( L" types " ).number ( header.types ).add ( L" objects " ).number ( header.objects ).add ( L" arrays " ).number ( header.arrays ).add ( L" plain " ).number ( header.plain_total ).add ( L" packed " ).number ( header.packed_total ).add ( L" blocks " ).number ( header.block_count ).add ( L" block bytes " ).number ( header.block_total ).add ( parsed ? L" parsed" : L" FAILED" ).add ( L" nodes " ).number ( document.nodes.count ( ) ).add ( L" bad type " ).number ( document.error_type ).add ( L" at " ).number ( document.error_at ).add ( L" unpacked " ).number ( document.first.count ( ) );

				if ( !document.first.empty ( ) ) {

					line.add ( L" tail" );

					for ( int32_t i = base::max ( 0, document.first.count ( ) - 48 ); i < document.first.count ( ); i++ )
						line.add ( L" " ).hex ( document.first [ static_cast < size_t > ( i ) ], 2 );

				}

				if ( !document.second.empty ( ) ) {

					line.add ( L" second " ).number ( document.second.count ( ) ).add ( L" tail" );

					for ( int32_t i = base::max ( 0, document.second.count ( ) - 72 ); i < document.second.count ( ); i++ )
						line.add ( L" " ).hex ( document.second [ static_cast < size_t > ( i ) ], 2 );

				}

			}

			append ( report, line );

		}

		for ( const assets::resource_reference& reference : info.references )
			append ( report, base::writer ( ).add ( L"ref " ).hex ( reference.id, 16 ).add ( L" " ).add ( reference.name.get ( ) ) );

		write_text ( resource_out, report );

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
			assets::format_kv3 ( document, 0, 0, tree, 40000000 );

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

		if ( argument ( L"--assets-survey" ) ) {

			base::list < base::text > keys;
			base::list < int32_t > counts;
			base::list < base::text > extensions;
			base::list < int32_t > totals;
			base::list < int32_t > sampled;
			int32_t sample_limit = static_cast < int32_t > ( number_argument ( L"--survey-limit", 40 ) );
			int32_t failures_listed = 0;

			auto tally = [ & ] ( base::list < base::text >& names, base::list < int32_t >& values, const wchar_t* key ) -> int32_t& {

				for ( int32_t i = 0; i < names.count ( ); i++ ) {

					if ( base::same_text ( names [ static_cast < size_t > ( i ) ].get ( ), key ) )
						return values [ static_cast < size_t > ( i ) ];

				}

				names.push ( base::text ( key ) );
				values.push ( 0 );

				return values [ static_cast < size_t > ( values.count ( ) - 1 ) ];

			};

			for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

				const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
				const wchar_t* dot = nullptr;

				for ( const wchar_t* at = entry.path.get ( ); *at; at++ )
					dot = *at == L'.' ? at : ( *at == L'/' ? nullptr : dot );

				const wchar_t* extension = dot ? dot : L"(none)";

				tally ( extensions, totals, extension )++;

				if ( !assets::ends_with_folded ( extension, L"_c" ) )
					continue;

				while ( sampled.count ( ) < totals.count ( ) )
					sampled.push ( 0 );

				int32_t& taken = tally ( extensions, sampled, extension );

				if ( taken >= sample_limit )
					continue;

				base::list < uint8_t > bytes;
				assets::resource_info info;

				if ( !assets::extract_asset ( archive, i, bytes ) ) {

					tally ( keys, counts, base::writer ( ).add ( extension ).add ( L" unreadable" ).text ( ) )++;

					continue;

				}

				taken++;

				if ( !assets::read_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

					tally ( keys, counts, base::writer ( ).add ( extension ).add ( L" not a resource" ).text ( ) )++;

					continue;

				}

				if ( assets::ends_with_folded ( extension, L".vtex_c" ) ) {

					uint64_t data_at = 0;
					uint64_t data_size = 0;

					if ( assets::find_resource_block ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), "DATA", data_at, data_size ) && data_size >= 40 ) {

						const uint8_t* header = bytes.data ( ) + data_at;
						base::writer texture_key;
						uint64_t extra_at = data_at + 32 + assets::read_u32 ( header + 32 );
						uint32_t extra_count = assets::read_u32 ( header + 36 );

						texture_key.add ( L"vtex format " ).number ( header [ 26 ] ).add ( L" flags " ).hex ( assets::read_u16 ( header + 2 ), 4 ).add ( L" depth " ).number ( assets::read_u16 ( header + 24 ) > 1 ? 2 : 1 );

						for ( uint32_t k = 0; k < extra_count && k < 8; k++ )
							texture_key.add ( L" extra " ).number ( assets::read_u32 ( bytes.data ( ) + extra_at + k * 12 ) );

						if ( ++tally ( keys, counts, texture_key.text ( ) ) == 1 )
							append ( report, base::writer ( ).add ( L"example " ).add ( texture_key.text ( ) ).add ( L" " ).add ( entry.path.get ( ) ) );

					}

				}

				for ( const assets::resource_block& block : info.blocks ) {

					base::writer key;
					int32_t version = assets::kv3_version ( bytes.data ( ) + block.offset, block.size );

					key.add ( extension ).add ( L" " ).add ( block.name ).add ( L" v" ).number ( info.version );

					if ( version ) {

						assets::kv3_document document;

						bool parsed = assets::parse_kv3 ( bytes.data ( ) + block.offset, block.size, document );

						key.add ( L" kv3 " ).number ( version ).add ( parsed ? L" parsed" : L" FAILED" );

						if ( !parsed && failures_listed < 30 ) {

							append ( report, base::writer ( ).add ( L"fail " ).add ( entry.path.get ( ) ).add ( L" " ).add ( block.name ).add ( L" nodes " ).number ( document.nodes.count ( ) ).add ( L" strings " ).number ( document.strings.count ( ) ) );
							failures_listed++;

						}

					}

					tally ( keys, counts, key.text ( ) )++;

				}

			}

			for ( int32_t i = 0; i < extensions.count ( ); i++ )
				append ( report, base::writer ( ).add ( L"ext " ).add ( extensions [ static_cast < size_t > ( i ) ].get ( ) ).add ( L" " ).number ( totals [ static_cast < size_t > ( i ) ] ) );

			for ( int32_t i = 0; i < keys.count ( ); i++ )
				append ( report, base::writer ( ).add ( L"block " ).add ( keys [ static_cast < size_t > ( i ) ].get ( ) ).add ( L" " ).number ( counts [ static_cast < size_t > ( i ) ] ) );

			write_text ( probe_out, report );

			return true;

		}

		int32_t shown = 0;

		for ( const assets::asset_entry& entry : archive.entries ) {

			if ( shown < static_cast < int32_t > ( number_argument ( L"--assets-limit", 400 ) ) && ( !match || base::contains_folded ( entry.path.get ( ), match ) ) ) {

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
	auto remote_report = [ & ] ( base::list < char >& lines, const wchar_t* step, int32_t, int32_t& failed, bool ok ) {

		append ( lines, base::writer ( ).add ( ok ? L"ok   " : L"FAIL " ).add ( step ) );

		if ( !ok )
			failed++;

	};
	int32_t none = 0;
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