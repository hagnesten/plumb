#include "plugins/models/tools/decimate/decimate.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::decimate_doc ( assets::editable_doc& doc, int32_t mesh, float keep, doc_history::doc_step* step, decimate_totals& out ) {

	out = decimate_totals ( );

	int32_t control = assets::control_block ( doc );
	int32_t meshes = assets::embedded_mesh_count ( doc );
	double error_sum = 0.0;

	if ( control < 0 || keep <= 0.0f || keep >= 1.0f )
		return false;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( int32_t m = 0; m < meshes; m++ ) {

		if ( mesh >= 0 && m != mesh )
			continue;

		base::list < assets::mesh_vertex_data > vertices;
		base::list < assets::mesh_index_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, vertices ) || vertices.empty ( ) || !assets::read_mesh_indices ( doc, m, buffers ) )
			continue;

		for ( assets::mesh_index_data& data : buffers ) {

			const assets::mesh_vertex_data* source = &vertices [ 0 ];

			for ( const assets::mesh_vertex_data& candidate : vertices )
				if ( candidate.buffer == data.buffer )
					source = &candidate;

			base::list < float > positions;

			positions.resize ( source->count * 3 );

			for ( int32_t v = 0; v < source->count; v++ )
				if ( !assets::mesh_position ( *source, v, positions.data ( ) + v * 3 ) )
					for ( int32_t k = 0; k < 3; k++ )
						positions [ static_cast < size_t > ( v * 3 + k ) ] = 0.0f;

			base::list < uint32_t > indices = data.values;
			assets::decimate_result result;

			if ( !assets::decimate_indices ( positions.data ( ), source->count, indices, keep, result ) || !result.collapses )
				continue;

			out.buffers++;
			out.changed_meshes.push ( m );
			out.changed_buffers.push ( source->buffer );
			out.before += result.triangles_before;
			out.after += result.triangles_after;
			out.locked += result.locked;
			out.collapses += result.collapses;
			out.boundary_before += assets::boundary_edge_count ( data.values );
			out.boundary_after += assets::boundary_edge_count ( indices );
			out.max_error = out.max_error > result.max_error ? out.max_error : result.max_error;
			error_sum += result.mean_error * result.collapses;

			if ( step ) {

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = data.block;
				raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			data.values = static_cast < base::list < uint32_t >&& > ( indices );
			assets::store_mesh_indices ( doc, data );

			if ( step )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

	}

	for ( int32_t m = 0; m < meshes && out.buffers > 0; m++ ) {

		if ( mesh >= 0 && m != mesh )
			continue;

		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, m, calls ) )
			continue;

		for ( int32_t c = 0; c < calls.count ( ); c++ ) {

			assets::read_topology_calls ( doc, m, calls );

			if ( c >= calls.count ( ) )
				break;

			const assets::topology_call& call = calls [ static_cast < size_t > ( c ) ];
			assets::topology_mesh current;
			assets::topology_edit edit;
			base::list < int32_t > blocks;
			base::list < int32_t > written;
			base::text problem;

			if ( call.meshlets || call.morphs || !assets::read_topology_mesh ( doc, call, current ) )
				continue;

			for ( int32_t t = 0; t + 2 < current.triangles.count ( ); t += 3 ) {

				uint32_t a = current.triangles [ static_cast < size_t > ( t ) ];
				uint32_t b = current.triangles [ static_cast < size_t > ( t + 1 ) ];
				uint32_t d = current.triangles [ static_cast < size_t > ( t + 2 ) ];

				if ( a == b || b == d || a == d )
					continue;

				edit.triangles.push ( a );
				edit.triangles.push ( b );
				edit.triangles.push ( d );

			}

			if ( edit.triangles.count ( ) == current.triangles.count ( ) || edit.triangles.empty ( ) || !assets::topology_blocks ( doc, call, blocks ) )
				continue;

			if ( step ) {

				bool tree_known = false;

				for ( const doc_history::doc_tree& tree : step->trees )
					tree_known = tree_known || tree.block == call.data_block;

				if ( !tree_known ) {

					doc_history::doc_tree& made = step->trees.emplace ( );

					made.block = call.data_block;
					made.before = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;

				}

				for ( int32_t block : blocks ) {

					bool raw_known = false;

					for ( const doc_history::doc_raw& raw : step->raws )
						raw_known = raw_known || raw.block == block;

					if ( !raw_known ) {

						doc_history::doc_raw& made = step->raws.emplace ( );

						made.block = block;
						made.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

					}

				}

			}

			int32_t dropped = ( current.triangles.count ( ) - edit.triangles.count ( ) ) / 3;

			if ( assets::apply_topology ( doc, call, edit, written, problem ) ) {

				out.compacted += dropped;
				out.compacted_calls++;

			}

		}

	}

	for ( int32_t k = 0; k < out.changed_meshes.count ( ); k++ ) {

		int32_t m = out.changed_meshes [ static_cast < size_t > ( k ) ];
		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, m, calls ) )
			continue;

		for ( const assets::topology_call& call : calls ) {

			if ( call.vertex_buffer != out.changed_buffers [ static_cast < size_t > ( k ) ] )
				continue;

			base::list < uint8_t > every;
			base::list < int32_t > blocks;
			assets::topology_mesh probe;

			if ( !assets::read_buffer_topology ( doc, m, call.vertex_buffer, probe ) )
				break;

			if ( step && assets::topology_blocks ( doc, call, blocks ) )
				for ( int32_t block : blocks ) {

					bool known = false;

					for ( const doc_history::doc_raw& raw : step->raws )
						known = known || raw.block == block;

					if ( !known ) {

						doc_history::doc_raw& made = step->raws.emplace ( );

						made.block = block;
						made.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

					}

				}

			every.fill ( static_cast < size_t > ( probe.vertex_count ), 1 );
			out.normals += assets::recompute_normals ( doc, call, every );

			break;

		}

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

	}

	out.mean_error = out.collapses ? error_sum / out.collapses : 0.0;

	return out.buffers > 0;

}

bool models::editor::model_set_view ( const wchar_t* mode, base::writer& note ) {

	const wchar_t* names [ 6 ] = { L"lit", L"albedo", L"normals", L"uv", L"clay", L"wireframe" };
	const plugin::scene_view views [ 6 ] = { plugin::scene_view::LIT, plugin::scene_view::ALBEDO, plugin::scene_view::NORMALS, plugin::scene_view::UV, plugin::scene_view::CLAY, plugin::scene_view::WIREFRAME };

	for ( int32_t k = 0; k < 6; k++ )
		if ( mode && base::same_text ( mode, names [ k ] ) ) {

			model_render_mode = views [ k ];
			note.add ( L"Viewport shows " ).add ( names [ k ] );
			redraw ( 2 );

			return true;

		}

	note.add ( L"Modes: lit, albedo, normals, uv, clay, wireframe." );

	return false;

}

bool models::editor::model_decimate ( int32_t mesh, float keep, base::writer& note ) {

	if ( !model_open || keep <= 0.0f || keep >= 1.0f ) {

		note.add ( L"Open a model and keep a share between 0 and 1, like 0.5." );

		return false;

	}

	doc_history::doc_step step;
	decimate_totals totals;

	if ( !decimate_doc ( model, mesh, keep, &step, totals ) ) {

		note.add ( L"Nothing to decimate: every vertex is on an open edge or seam, or the mesh cannot be edited." );

		return false;

	}

	note.add ( L"Decimated " ).number ( totals.before ).add ( L" to " ).number ( totals.after ).add ( L" triangles, error max " ).fixed ( totals.max_error, 2 ).add ( L", mean " ).fixed ( totals.mean_error, 3 ).add ( L"; " ).number ( totals.normals ).add ( L" normals recomputed" );
	step.label = base::text ( base::writer ( ).add ( L"Decimate to " ).number ( totals.after ).add ( L" triangles" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}