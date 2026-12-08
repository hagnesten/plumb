#ifdef PLUMB_HARNESS

#include "plugins/models/harness/geometry_all/geometry_all.h"
#include "plugins/models/tools/geometry/geometry.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_geometry_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-geometry-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t skipped_meshlets = 0;
	int32_t skipped_morphs = 0;
	int32_t skipped_other = 0;
	int32_t refused = 0;
	int32_t morph_tested = 0;
	int32_t morph_edited = 0;
	int32_t morph_refused = 0;
	int32_t morph_listed = 0;
	int32_t op_listed [ models::geometry_op_count ] = { };
	int64_t op_runs [ models::geometry_op_count ] = { };
	int64_t op_ok [ models::geometry_op_count ] = { };
	int64_t vertices_added = 0;
	int64_t normals_checked = 0;
	int64_t triangles_added = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"geometry", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		base::list < models::vertex_span > spans;
		int32_t span_total = 0;
		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		assets::topology_call call;
		assets::topology_mesh mesh;
		bool saw_meshlets = false;
		bool saw_morphs = false;

		if ( !models::build_vertex_spans ( doc, spans, span_total ) || spans.empty ( ) ) {

			skipped_other++;

			continue;

		}

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				const assets::topology_call& candidate = calls [ static_cast < size_t > ( c ) ];
				bool has_span = false;

				for ( const models::vertex_span& span : spans )
					has_span = has_span || ( span.mesh == m && span.buffer == candidate.vertex_buffer );

				saw_meshlets = saw_meshlets || candidate.meshlets;
				saw_morphs = saw_morphs || candidate.morphs;

				if ( !has_span || candidate.meshlets || candidate.morphs || candidate.count < 6 || !assets::read_topology_mesh ( doc, candidate, mesh ) )
					continue;

				pick_mesh = m;
				pick_call = c;
				call = candidate;

			}

		}

		for ( int32_t m = 0; saw_morphs && m < assets::embedded_mesh_count ( doc ); m++ ) {

			base::list < assets::topology_call > calls;
			bool done_mesh = false;
			int32_t last_buffer = -1;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( const models::vertex_span& span : spans )
				if ( span.mesh == m )
					last_buffer = base::max ( last_buffer, span.buffer );

			for ( const assets::topology_call& candidate : calls ) {

				if ( candidate.vertex_buffer != last_buffer )
					continue;

				assets::topology_mesh morph_mesh;
				const models::vertex_span* morph_span = nullptr;

				for ( const models::vertex_span& span : spans )
					if ( span.mesh == m && span.buffer == candidate.vertex_buffer )
						morph_span = &span;

				if ( done_mesh || !candidate.morphs || !morph_span || candidate.count < 6 || !assets::read_topology_mesh ( doc, candidate, morph_mesh ) )
					continue;

				done_mesh = true;
				morph_tested++;

				assets::editable_doc work = doc;
				base::list < uint8_t > before_bytes;
				base::list < int32_t > selection;
				doc_history::doc_step step;
				base::list < models::geometry_added > added;
				base::text problem;
				int32_t control = assets::control_block ( work );
				const assets::kv3_tree& ctrl = work.blocks [ static_cast < size_t > ( control ) ].tree;
				int32_t embedded = ctrl.items [ static_cast < size_t > ( assets::tree_child ( ctrl, ctrl.root, L"embedded_meshes" ) ) ].children [ static_cast < size_t > ( m ) ];
				int32_t morph_block = static_cast < int32_t > ( assets::tree_number ( ctrl, embedded, L"m_nMorphBlock", assets::tree_number ( ctrl, embedded, L"morph_block", -1.0 ) ) );
				base::list < char > morph_before;
				base::list < char > morph_after;

				if ( morph_block >= 0 && morph_block < work.blocks.count ( ) && work.blocks [ static_cast < size_t > ( morph_block ) ].structured )
					assets::kv3_write_text ( work.blocks [ static_cast < size_t > ( morph_block ) ].tree, morph_before );

				for ( assets::editable_block& block : work.blocks )
					block.changed = false;

				assets::save_editable_doc ( work, before_bytes );

				for ( int32_t k = 0; k < 3; k++ )
					selection.push ( morph_span->first + static_cast < int32_t > ( morph_mesh.triangles [ static_cast < size_t > ( k ) ] ) );

				int32_t result = models::geometry_doc ( work, spans, selection, 0, 2.0f, 1.0f, &step, added, problem );
				const wchar_t* morph_failure = nullptr;

				if ( result <= 0 ) {

					if ( problem.get ( ) && base::contains_folded ( problem.get ( ), L"morph" ) )
						morph_refused++;
					else
						morph_failure = L"a morph mesh edit failed without a morph reason";

				} else {

					base::list < uint8_t > saved;
					assets::editable_doc reloaded;
					assets::editable_compare compared;
					doc_history::history history;
					base::list < uint8_t > restored;

					if ( morph_block >= 0 && morph_block < work.blocks.count ( ) && work.blocks [ static_cast < size_t > ( morph_block ) ].structured )
						assets::kv3_write_text ( work.blocks [ static_cast < size_t > ( morph_block ) ].tree, morph_after );

					if ( morph_after.count ( ) != morph_before.count ( ) )
						morph_failure = L"the morph block changed";

					for ( int32_t b = 0; !morph_failure && b < morph_after.count ( ); b++ )
						if ( morph_after [ static_cast < size_t > ( b ) ] != morph_before [ static_cast < size_t > ( b ) ] )
							morph_failure = L"the morph block changed";

					if ( !morph_failure && ( !assets::save_editable_doc ( work, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( work, reloaded, compared ) ) )
						morph_failure = L"the edited morph mesh does not reload identically";

					history.commit ( work, static_cast < doc_history::doc_step&& > ( step ) );
					history.undo ( work );
					assets::save_editable_doc ( work, restored );

					bool same = restored.count ( ) == before_bytes.count ( );

					for ( int32_t b = 0; same && b < restored.count ( ); b++ )
						same = restored [ static_cast < size_t > ( b ) ] == before_bytes [ static_cast < size_t > ( b ) ];

					if ( !morph_failure && !same )
						morph_failure = L"the morph mesh edit does not undo exactly";

					if ( !morph_failure )
						morph_edited++;

				}

				if ( morph_failure && morph_listed++ < 10 )
					append ( report, base::writer ( ).add ( L"FAIL morph: " ).add ( morph_failure ).add ( L" " ).add ( problem.get ( ) ? problem.get ( ) : L"" ).add ( L" " ).add ( entry.path.get ( ) ) );

			}

		}

		if ( pick_call < 0 ) {

			if ( saw_meshlets )
				skipped_meshlets++;
			else if ( saw_morphs )
				skipped_morphs++;
			else
				skipped_other++;

			continue;

		}

		const models::vertex_span* span = nullptr;

		for ( const models::vertex_span& candidate : spans )
			if ( candidate.mesh == pick_mesh && candidate.buffer == call.vertex_buffer )
				span = &candidate;

		base::list < int32_t > canon;
		int32_t face_count = mesh.triangles.count ( ) / 3;
		int32_t first = -1;
		int32_t far = -1;
		base::list < assets::cell_vertex > far_list;

		assets::canonical_vertices ( mesh, canon );

		auto live = [ & ] ( int32_t f ) {

			int32_t a = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 ) ] ) ];
			int32_t b = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] ) ];
			int32_t c = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] ) ];
			float normal [ 3 ] = { };

			assets::face_normal ( mesh, f, normal );

			return a != b && b != c && a != c && normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] > 1e-6f;

		};

		auto alone = [ & ] ( int32_t f ) {

			int32_t covered = 0;

			for ( int32_t g = 0; g < face_count && covered < 2; g++ ) {

				bool inside = true;

				for ( int32_t k = 0; k < 3; k++ ) {

					uint32_t corner = mesh.triangles [ static_cast < size_t > ( g * 3 + k ) ];

					inside = inside && ( corner == mesh.triangles [ static_cast < size_t > ( f * 3 ) ] || corner == mesh.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] || corner == mesh.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] );

				}

				covered += inside ? 1 : 0;

			}

			return covered == 1;

		};

		for ( int32_t f = 0; f < face_count && first < 0 && f < 64; f++ )
			if ( live ( f ) && alone ( f ) )
				first = f;

		if ( first < 0 ) {

			skipped_other++;

			continue;

		}

		for ( int32_t f = 0; f < face_count; f++ ) {

			if ( f == first || !live ( f ) )
				continue;

			bool touches = false;

			for ( int32_t a = 0; a < 3; a++ )
				for ( int32_t b = 0; b < 3; b++ )
					touches = touches || canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 + a ) ] ) ] == canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( first * 3 + b ) ] ) ];

			if ( touches )
				continue;

			float d = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float delta = mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( f * 3 ) ] ) * 3 + k ] - mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( first * 3 ) ] ) * 3 + k ];

				d += delta * delta;

			}

			assets::cell_vertex& candidate = far_list.emplace ( );

			candidate.cell = static_cast < uint64_t > ( d * 1024.0f );
			candidate.vertex = f;

		}

		base::sort ( far_list.data ( ), far_list.count ( ), [ ] ( const assets::cell_vertex& a, const assets::cell_vertex& b ) { return a.cell > b.cell; } );

		auto only_two = [ & ] ( int32_t other ) {

			int32_t covered = 0;

			for ( int32_t g = 0; g < face_count && covered <= 2; g++ ) {

				bool inside = true;

				for ( int32_t k = 0; k < 3 && inside; k++ ) {

					uint32_t corner = mesh.triangles [ static_cast < size_t > ( g * 3 + k ) ];
					bool found = false;

					for ( int32_t j = 0; j < 3; j++ )
						found = found || corner == mesh.triangles [ static_cast < size_t > ( first * 3 + j ) ] || corner == mesh.triangles [ static_cast < size_t > ( other * 3 + j ) ];

					inside = found;

				}

				covered += inside ? 1 : 0;

			}

			return covered == 2;

		};

		for ( int32_t k = 0; k < far_list.count ( ) && k < 32 && far < 0; k++ )
			if ( alone ( far_list [ static_cast < size_t > ( k ) ].vertex ) && only_two ( far_list [ static_cast < size_t > ( k ) ].vertex ) )
				far = far_list [ static_cast < size_t > ( k ) ].vertex;

		base::list < uint8_t > original;
		assets::model_mesh before;
		base::text problem;

		assets::save_editable_doc ( doc, original );
		assets::load_vmdl ( original.data ( ), static_cast < uint64_t > ( original.count ( ) ), before, problem );

		tested++;

		const wchar_t* failure = nullptr;
		doc_history::history steps;
		bool has_normals = false;
		base::list < assets::mesh_vertex_data > normal_probe;

		if ( assets::read_mesh_vertices ( doc, pick_mesh, normal_probe ) )
			for ( const assets::mesh_vertex_data& candidate : normal_probe )
				if ( candidate.buffer == call.vertex_buffer )
					has_normals = candidate.normal_offset >= 0 && ( candidate.normal_format == assets::format_r32_uint || candidate.normal_format == assets::format_rgba8_unorm || candidate.normal_format == assets::format_rgba8_uint || candidate.normal_format == assets::format_float3 || candidate.normal_format == assets::format_float4 );

		for ( int32_t op = 0; op < models::geometry_op_count && !failure; op++ ) {

			if ( op == 6 && far < 0 )
				continue;

			if ( op == models::geometry_normals_op && !has_normals )
				continue;

			base::list < int32_t > selection;

			for ( int32_t k = 0; k < 3; k++ )
				selection.push ( span->first + static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( first * 3 + k ) ] ) );

			if ( op == 6 )
				for ( int32_t k = 0; k < 3; k++ )
					selection.push ( span->first + static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( far * 3 + k ) ] ) );

			float amounts [ models::geometry_op_count ] = { 2.0f, 0.25f, 0.25f, 0.0f, 1e6f, 0.0f, 0.0f, 0.0f };
			doc_history::doc_step step;
			base::list < models::geometry_added > added;
			int32_t done = models::geometry_doc ( doc, spans, selection, op, amounts [ op ], 1.0f, &step, added, problem );

			op_runs [ op ]++;

			if ( done <= 0 && op == 4 && problem.get ( ) && base::contains_folded ( problem.get ( ), L"every triangle" ) ) {

				op_ok [ op ]++;
				refused++;

				continue;

			}

			if ( done <= 0 ) {

				failure = L"an operation changed nothing";

				if ( op_listed [ op ]++ < 6 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( models::geometry_op_names [ op ] ).add ( L" did nothing: " ).add ( problem.get ( ) ? problem.get ( ) : L"" ).add ( L" " ).add ( entry.path.get ( ) ) );

				break;

			}

			base::list < uint8_t > saved;
			assets::model_mesh after;
			base::text after_problem;
			int32_t new_vertices = 0;

			for ( const models::geometry_added& item : added )
				new_vertices += item.count;

			assets::save_editable_doc ( doc, saved );

			if ( !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, after_problem ) )
				failure = L"the edited model does not load";
			else if ( after.vertices.count ( ) != before.vertices.count ( ) + new_vertices )
				failure = L"the vertex count is not the old count plus the new vertices";
			else {

				int32_t index_delta = after.indices.count ( ) - before.indices.count ( );
				bool counts_ok = true;

				if ( op <= 2 )
					counts_ok = index_delta == 18 && new_vertices == 3;
				else if ( op == 3 )
					counts_ok = index_delta == 0 && new_vertices == 3;
				else if ( op == 4 )
					counts_ok = index_delta <= -3 && new_vertices == 0;
				else if ( op == 5 )
					counts_ok = index_delta == static_cast < int32_t > ( call.count ) && new_vertices > 0;
				else if ( op == 6 )
					counts_ok = index_delta == 12 && new_vertices == 0;
				else if ( op == 7 || op == models::geometry_normals_op )
					counts_ok = index_delta == 0 && new_vertices == 0;

				if ( !counts_ok )
					failure = L"index or vertex counts are not what the operation should make";

				triangles_added += index_delta / 3;
				vertices_added += new_vertices;

			}

			if ( !failure && ( op == 0 || op == models::geometry_normals_op ) ) {

				base::list < assets::topology_call > calls;
				base::list < assets::mesh_vertex_data > vertex_list;
				assets::topology_mesh now;
				base::list < float > geometric;

				if ( assets::read_topology_calls ( doc, pick_mesh, calls ) && pick_call < calls.count ( ) && assets::read_buffer_topology ( doc, pick_mesh, call.vertex_buffer, now ) && assets::read_mesh_vertices ( doc, pick_mesh, vertex_list ) ) {

					const assets::mesh_vertex_data* data = nullptr;

					for ( const assets::mesh_vertex_data& candidate : vertex_list )
						if ( candidate.buffer == call.vertex_buffer )
							data = &candidate;

					assets::geometric_normals ( now, geometric );

					int32_t from = op == 0 ? mesh.vertex_count : 0;
					int32_t to = op == 0 ? now.vertex_count : 0;

					if ( op == models::geometry_normals_op )
						for ( int32_t k = 0; k < 3; k++ )
							from = k == 0 ? static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( first * 3 ) ] ) : from;

					to = op == models::geometry_normals_op ? from + 1 : to;

					for ( int32_t v = from; data && data->normal_offset >= 0 && v < to && !failure; v++ ) {

						float normal [ 3 ] = { };
						float tangent [ 3 ] = { };
						float sign = 1.0f;
						const float* g = geometric.data ( ) + static_cast < size_t > ( v ) * 3;

						if ( !assets::decode_vertex_normal ( data->bytes.data ( ) + static_cast < size_t > ( v ) * data->stride, data->normal_offset, data->normal_format, normal, tangent, sign ) )
							continue;

						normals_checked++;

						if ( normal [ 0 ] * g [ 0 ] + normal [ 1 ] * g [ 1 ] + normal [ 2 ] * g [ 2 ] < 0.99f )
							failure = L"a written normal does not match the geometry";
						else if ( data->normal_format != assets::format_float3 && data->normal_format != assets::format_float4 && math::abs ( normal [ 0 ] * tangent [ 0 ] + normal [ 1 ] * tangent [ 1 ] + normal [ 2 ] * tangent [ 2 ] ) > ( data->normal_format == assets::format_r32_uint ? 0.01f : 0.08f ) )
							failure = L"a written tangent is not perpendicular to its normal";

					}

				}

			}

			if ( !failure && op == 0 ) {

				assets::topology_mesh moved;
				base::list < assets::topology_call > calls;
				float normal [ 3 ] = { };
				float sign = assets::outward_sign ( mesh );

				assets::face_normal ( mesh, first, normal );

				float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

				if ( assets::read_topology_calls ( doc, pick_mesh, calls ) && pick_call < calls.count ( ) && assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], moved ) ) {

					for ( int32_t k = 0; k < 3 && !failure; k++ ) {

						int32_t source = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( first * 3 + k ) ] );
						int32_t copy = mesh.vertex_count + k;
						float error = 0.0f;

						for ( int32_t axis = 0; axis < 3; axis++ ) {

							float expected = mesh.positions [ static_cast < size_t > ( source ) * 3 + axis ] + normal [ axis ] / length * sign * 2.0f;

							error = base::max ( error, math::abs ( moved.positions [ static_cast < size_t > ( copy ) * 3 + axis ] - expected ) );

						}

						if ( error > 1e-3f * base::max ( 1.0f, math::abs ( mesh.positions [ static_cast < size_t > ( source ) * 3 ] ) ) )
							failure = L"extruded vertices are not two units along the face normal";

					}

				} else
					failure = L"the extruded mesh cannot be read back";

				assets::editable_doc reloaded;
				assets::editable_compare compared;

				if ( !failure && ( !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
					failure = L"the extruded model does not reload identically";

			}

			steps.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
			steps.undo ( doc );

			base::list < uint8_t > restored;

			assets::save_editable_doc ( doc, restored );

			bool same = restored.count ( ) == original.count ( );

			for ( int32_t b = 0; same && b < restored.count ( ); b++ )
				same = restored [ static_cast < size_t > ( b ) ] == original [ static_cast < size_t > ( b ) ];

			if ( !failure && !same )
				failure = L"undo does not restore the original bytes";

			if ( failure ) {

				if ( op_listed [ op ]++ < 6 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( models::geometry_op_names [ op ] ).add ( L": " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

			} else
				op_ok [ op ]++;

		}

		if ( !failure )
			passed++;

	}

	base::writer line;

	line.add ( L"models " ).number ( models ).add ( L" tested " ).number ( tested ).add ( L" all nine operations, reload counts and exact undo " ).number ( passed ).add ( L" skipped: meshlets " ).number ( skipped_meshlets ).add ( L" morphs " ).number ( skipped_morphs ).add ( L" other " ).number ( skipped_other ).add ( L" welds refused because they would empty a draw call " ).number ( refused ).add ( L" morph meshes tried " ).number ( morph_tested ).add ( L" extruded with the morph block unchanged, an identical reload and an exact undo " ).number ( morph_edited ).add ( L" refused for morph numbering " ).number ( morph_refused ).add ( L" vertices added " ).number ( vertices_added ).add ( L" written normals checked " ).number ( normals_checked ).add ( L" triangles changed " ).number ( triangles_added );

	for ( int32_t op = 0; op < models::geometry_op_count; op++ )
		line.add ( L" | " ).add ( models::geometry_op_names [ op ] ).add ( L" " ).number ( op_ok [ op ] ).add ( L"/" ).number ( op_runs [ op ] );

	append ( report, line );
	write_text ( out_path, report );

	return true;

}

#endif