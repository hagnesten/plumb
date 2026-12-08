#ifdef PLUMB_HARNESS

#include "plugins/models/harness/import_all/import_all.h"
#include "plugins/models/tools/importer/importer.h"
#include "plugins/models/tools/skeleton/skeleton.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void harness::sphere_obj ( base::list < char >& out ) {

	base::writer text;

	out.clear ( );

	auto flush = [ & ] ( ) {

		for ( const wchar_t* at = text.text ( ); *at; at++ )
			out.push ( static_cast < char > ( *at == 0x2212 ? L'-' : *at ) );

		text.clear ( );

	};

	for ( int32_t r = 0; r <= import_rings; r++ ) {

		for ( int32_t s = 0; s <= import_segments; s++ ) {

			float theta = 3.14159265f * static_cast < float > ( r ) / static_cast < float > ( import_rings );
			float phi = 6.28318531f * static_cast < float > ( s ) / static_cast < float > ( import_segments );
			float st = 0.0f;
			float ct = 1.0f;
			float sp = 0.0f;
			float cp = 1.0f;

			math::sin_cos ( theta, st, ct );
			math::sin_cos ( phi, sp, cp );
			text.add ( L"v " ).fixed ( st * cp * import_radius, 6 ).add ( L" " ).fixed ( ct * import_radius + 20.0f, 6 ).add ( L" " ).fixed ( st * sp * import_radius, 6 ).add ( L"\n" );
			text.add ( L"vn " ).fixed ( st * cp, 6 ).add ( L" " ).fixed ( ct, 6 ).add ( L" " ).fixed ( st * sp, 6 ).add ( L"\n" );
			text.add ( L"vt " ).fixed ( static_cast < double > ( s ) / import_segments, 6 ).add ( L" " ).fixed ( 1.0 - static_cast < double > ( r ) / import_rings, 6 ).add ( L"\n" );
			flush ( );

		}

	}

	for ( int32_t r = 0; r < import_rings; r++ ) {

		for ( int32_t s = 0; s < import_segments; s++ ) {

			int32_t a = r * ( import_segments + 1 ) + s + 1;
			int32_t b = a + 1;
			int32_t c = a + import_segments + 1;
			int32_t d = c + 1;

			text.add ( L"f " ).number ( a ).add ( L"/" ).number ( a ).add ( L"/" ).number ( a ).add ( L" " ).number ( c ).add ( L"/" ).number ( c ).add ( L"/" ).number ( c ).add ( L" " ).number ( b ).add ( L"/" ).number ( b ).add ( L"/" ).number ( b ).add ( L"\n" );
			text.add ( L"f " ).number ( b ).add ( L"/" ).number ( b ).add ( L"/" ).number ( b ).add ( L" " ).number ( c ).add ( L"/" ).number ( c ).add ( L"/" ).number ( c ).add ( L" " ).number ( d ).add ( L"/" ).number ( d ).add ( L"/" ).number ( d ).add ( L"\n" );
			flush ( );

		}

	}

}

void harness::sphere_smd ( const wchar_t* root, const wchar_t* child, base::list < char >& out ) {

	base::writer text;

	out.clear ( );

	auto flush = [ & ] ( ) {

		for ( const wchar_t* at = text.text ( ); *at; at++ )
			out.push ( static_cast < char > ( *at == 0x2212 ? L'-' : *at ) );

		text.clear ( );

	};

	text.add ( L"version 1\nnodes\n0 \"" ).add ( root ).add ( L"\" -1\n1 \"" ).add ( child ).add ( L"\" 0\nend\nskeleton\ntime 0\n0 0 0 0 0 0 0\n1 0 0 25 0 0 0\nend\ntriangles\n" );

	auto corner = [ & ] ( int32_t r, int32_t s ) {

		float theta = 3.14159265f * static_cast < float > ( r ) / static_cast < float > ( import_rings );
		float phi = 6.28318531f * static_cast < float > ( s ) / static_cast < float > ( import_segments );
		float st = 0.0f;
		float ct = 1.0f;
		float sp = 0.0f;
		float cp = 1.0f;

		math::sin_cos ( theta, st, ct );
		math::sin_cos ( phi, sp, cp );

		bool upper = r * 2 < import_rings;

		text.add ( L"0 " ).fixed ( st * cp * import_radius, 6 ).add ( L" " ).fixed ( st * sp * import_radius, 6 ).add ( L" " ).fixed ( ct * import_radius + 20.0f, 6 );
		text.add ( L" " ).fixed ( st * cp, 6 ).add ( L" " ).fixed ( st * sp, 6 ).add ( L" " ).fixed ( ct, 6 );
		text.add ( L" " ).fixed ( static_cast < double > ( s ) / import_segments, 6 ).add ( L" " ).fixed ( 1.0 - static_cast < double > ( r ) / import_rings, 6 );

		if ( upper )
			text.add ( L" 2 0 0.5 1 0.5\n" );
		else
			text.add ( L" 1 0 1\n" );

		flush ( );

	};

	for ( int32_t r = 0; r < import_rings; r++ ) {

		for ( int32_t s = 0; s < import_segments; s++ ) {

			text.add ( L"plumb_sphere\n" );
			corner ( r, s );
			corner ( r, s + 1 );
			corner ( r + 1, s );
			text.add ( L"plumb_sphere\n" );
			corner ( r, s + 1 );
			corner ( r + 1, s + 1 );
			corner ( r + 1, s );

		}

	}

	text.add ( L"end\n" );
	flush ( );

}

bool harness::model_import_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-import-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t skinned_tested = 0;
	int32_t skinned_passed = 0;
	int32_t skipped = 0;
	int32_t listed = 0;
	int64_t vertices = 0;
	base::list < char > obj_text;
	assets::obj_scene obj_scene;
	assets::import_mesh sphere;

	sphere_obj ( obj_text );

	if ( !assets::read_obj ( reinterpret_cast < const uint8_t* > ( obj_text.data ( ) ), static_cast < uint64_t > ( obj_text.count ( ) ), obj_scene ) || !assets::import_from_obj ( obj_scene, sphere ) ) {

		append ( report, base::writer ( ).add ( L"FAIL the test sphere does not read as .obj" ) );
		write_text ( out_path, report );

		return true;

	}

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"import", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( argument ( L"--model-filter" ) && !base::contains_folded ( entry.path.get ( ), argument ( L"--model-filter" ) ) ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		assets::topology_call call;

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				assets::topology_mesh probe;

				if ( calls [ static_cast < size_t > ( c ) ].meshlets || calls [ static_cast < size_t > ( c ) ].morphs || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( c ) ], probe ) || probe.triangles.empty ( ) )
					continue;

				pick_mesh = m;
				pick_call = c;
				call = calls [ static_cast < size_t > ( c ) ];

			}

		}

		if ( pick_call < 0 ) {

			skipped++;

			continue;

		}

		base::list < assets::mesh_vertex_data > vertex_list;
		const assets::mesh_vertex_data* layout = nullptr;

		assets::read_mesh_vertices ( doc, pick_mesh, vertex_list );

		for ( const assets::mesh_vertex_data& candidate : vertex_list )
			if ( candidate.buffer == call.vertex_buffer )
				layout = &candidate;

		if ( !layout ) {

			skipped++;

			continue;

		}

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		assets::editable_doc original = doc;
		base::list < uint8_t > original_bytes;
		bool skinned = layout->index_offset >= 0 && assets::skeleton_bone_count ( doc ) > 0;
		bool layout_rigid = layout->weight_offset < 0;
		const wchar_t* failure = nullptr;

		assets::save_editable_doc ( doc, original_bytes );
		tested++;

		for ( int32_t pass = 0; pass < ( skinned ? 2 : 1 ) && !failure; pass++ ) {

			assets::import_mesh source = sphere;
			base::list < char > smd_text;
			base::text root_name;

			if ( pass == 1 ) {

				assets::smd_scene smd;

				root_name = base::text ( assets::skeleton_bone_name ( doc, 0 ) );
				sphere_smd ( root_name.get ( ), L"plumb_import_bone", smd_text );

				if ( !assets::read_smd ( reinterpret_cast < const uint8_t* > ( smd_text.data ( ) ), static_cast < uint64_t > ( smd_text.count ( ) ), smd ) || !assets::import_from_smd ( smd, source ) ) {

					failure = L"the test sphere does not read as .smd";

					break;

				}

				skinned_tested++;

			}

			int32_t bones_before = assets::skeleton_bone_count ( doc );
			assets::import_result result;
			int32_t bones_added = 0;
			base::text problem;
			assets::editable_doc before = doc;
			base::list < bool > touched;
			doc_history::doc_step step;

			for ( assets::editable_block& block : doc.blocks )
				block.changed = false;

			if ( !models::import_mesh_doc ( doc, pick_mesh, pick_call, source, pass == 1, result, bones_added, problem ) ) {

				failure = L"the import failed";

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL import: " ).add ( problem.get ( ) ? problem.get ( ) : L"" ).add ( L" " ).add ( entry.path.get ( ) ) );

				break;

			}

			for ( const assets::editable_block& block : doc.blocks )
				touched.push ( block.changed );

			models::snapshot_step ( before, doc, touched, step );

			base::list < assets::topology_call > calls;
			assets::topology_mesh now;
			base::list < assets::mesh_vertex_data > after_list;
			const assets::mesh_vertex_data* data = nullptr;
			int32_t count = assets::import_vertex_count ( source );
			int32_t first = 0;

			if ( !assets::read_topology_calls ( doc, pick_mesh, calls ) || pick_call >= calls.count ( ) || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], now ) || !assets::read_mesh_vertices ( doc, pick_mesh, after_list ) )
				failure = L"the imported draw call cannot be read back";

			for ( const assets::mesh_vertex_data& candidate : after_list )
				if ( candidate.buffer == call.vertex_buffer )
					data = &candidate;

			if ( !failure && ( !data || now.triangles.count ( ) != source.triangles.count ( ) ) )
				failure = L"the draw call does not draw the imported triangles";

			first = data ? data->count - count : 0;

			for ( int32_t t = 0; !failure && t < source.triangles.count ( ); t++ )
				if ( now.triangles [ static_cast < size_t > ( t ) ] != static_cast < uint32_t > ( first ) + source.triangles [ static_cast < size_t > ( t ) ] )
					failure = L"a triangle points at the wrong vertex";

			for ( int32_t v = 0; !failure && v < count; v++ ) {

				const uint8_t* vertex = data->bytes.data ( ) + static_cast < size_t > ( first + v ) * data->stride;
				float position [ 3 ] = { };

				assets::mesh_position ( *data, first + v, position );

				for ( int32_t k = 0; k < 3; k++ )
					if ( math::abs ( position [ k ] - source.positions [ static_cast < size_t > ( v ) * 3 + k ] ) > 1e-4f )
						failure = L"an imported position moved";

				if ( !failure && data->uv_offset >= 0 ) {

					assets::vertex_field field;
					float uv [ 2 ] = { };

					field.format = data->uv_format;
					field.offset = data->uv_offset;

					if ( assets::read_field ( vertex, field, 2, uv ) && ( math::abs ( uv [ 0 ] - source.uvs [ static_cast < size_t > ( v ) * 2 ] ) > 2e-3f || math::abs ( uv [ 1 ] - source.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] ) > 2e-3f ) )
						failure = L"an imported UV is wrong";

				}

				float normal [ 3 ] = { };
				float tangent [ 3 ] = { };
				float sign = 1.0f;

				if ( !failure && data->normal_offset >= 0 && source.normals.count ( ) == count * 3 && assets::decode_vertex_normal ( vertex, data->normal_offset, data->normal_format, normal, tangent, sign ) ) {

					const float* expected = source.normals.data ( ) + static_cast < size_t > ( v ) * 3;
					float length = math::sqrt ( expected [ 0 ] * expected [ 0 ] + expected [ 1 ] * expected [ 1 ] + expected [ 2 ] * expected [ 2 ] );

					if ( length > 0.5f && ( normal [ 0 ] * expected [ 0 ] + normal [ 1 ] * expected [ 1 ] + normal [ 2 ] * expected [ 2 ] ) / length < 0.99f )
						failure = L"an imported normal is wrong";

				}

			}

			if ( !failure && pass == 1 ) {

				int32_t added_index = assets::skeleton_bone_index ( doc, L"plumb_import_bone" );
				base::list < uint8_t > saved;
				assets::model_mesh loaded;
				base::list < models::vertex_span > spans;
				int32_t total = 0;

				if ( bones_added != 1 || assets::skeleton_bone_count ( doc ) != bones_before + 1 || added_index < 0 )
					failure = L"the new bone was not added once";
				else if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), loaded, problem ) || !models::build_vertex_spans ( doc, spans, total ) )
					failure = L"the skinned import does not reload";
				else {

					int32_t base_index = -1;

					for ( const models::vertex_span& span : spans )
						if ( span.mesh == pick_mesh && span.buffer == call.vertex_buffer )
							base_index = span.first + first;

					for ( int32_t v = 0; !failure && base_index >= 0 && v < count && base_index + v < loaded.vertices.count ( ); v++ ) {

						const assets::model_vertex& vertex = loaded.vertices [ static_cast < size_t > ( base_index + v ) ];
						float want_root = 0.0f;
						float want_child = 0.0f;
						float got_root = 0.0f;
						float got_child = 0.0f;

						for ( int32_t k = 0; k < 4; k++ ) {

							int32_t joint = source.joints [ static_cast < size_t > ( v ) * 4 + k ];
							float weight = source.weights [ static_cast < size_t > ( v ) * 4 + k ];

							want_root += joint == 0 ? weight : 0.0f;
							want_child += joint == 1 ? weight : 0.0f;
							got_root += vertex.bones [ k ] == 0 ? vertex.weights [ k ] : 0.0f;
							got_child += vertex.bones [ k ] == added_index ? vertex.weights [ k ] : 0.0f;

						}

						if ( layout_rigid ) {

							bool root_wins = want_root >= want_child;

							want_root = root_wins ? 1.0f : 0.0f;
							want_child = root_wins ? 0.0f : 1.0f;

						}

						if ( math::abs ( want_root - got_root ) > 0.01f || math::abs ( want_child - got_child ) > 0.01f ) {

							failure = L"imported skin weights reload on the wrong bones";

							if ( listed < 30 )
								append ( report, base::writer ( ).add ( L"vertex " ).number ( v ).add ( L" wants root " ).fixed ( want_root, 3 ).add ( L" child " ).fixed ( want_child, 3 ).add ( L" got bones " ).number ( vertex.bones [ 0 ] ).add ( L"/" ).fixed ( vertex.weights [ 0 ], 3 ).add ( L" " ).number ( vertex.bones [ 1 ] ).add ( L"/" ).fixed ( vertex.weights [ 1 ], 3 ).add ( L" added bone " ).number ( added_index ).add ( L" model bones " ).number ( loaded.bones.count ( ) ).add ( L" skeleton bones " ).number ( assets::skeleton_bone_count ( doc ) ) );

						}

					}

					if ( !failure && base_index < 0 )
						failure = L"the imported vertices are not in the reloaded model";

				}

			}

			if ( !failure ) {

				base::list < uint8_t > saved;
				assets::editable_doc reloaded;
				assets::editable_compare compared;

				if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
					failure = L"the imported model does not reload identically";

			}

			doc_history::history history;

			history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
			history.undo ( doc );

			base::list < uint8_t > restored;

			assets::save_editable_doc ( doc, restored );

			bool same = restored.count ( ) == original_bytes.count ( );

			for ( int32_t b = 0; same && b < restored.count ( ); b++ )
				same = restored [ static_cast < size_t > ( b ) ] == original_bytes [ static_cast < size_t > ( b ) ];

			if ( !failure && !same )
				failure = L"undo does not restore the original bytes";

			if ( !failure ) {

				vertices += count;
				skinned_passed += pass == 1 ? 1 : 0;

			}

		}

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		} else
			passed++;

	}

	append ( report, base::writer ( ).add ( L"models with an importable draw call " ).number ( tested ).add ( L" took a new .obj sphere (positions, UVs, normals, triangles, an identical reload and an exact undo) " ).number ( passed ).add ( L" skinned ones also took a .smd sphere with a new bone and split weights " ).number ( skinned_passed ).add ( L" of " ).number ( skinned_tested ).add ( L" vertices imported " ).number ( vertices ).add ( L" skipped without a plain draw call " ).number ( skipped ) );
	write_text ( out_path, report );

	return true;

}

#endif