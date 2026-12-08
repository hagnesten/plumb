#include "plugins/models/tools/subdivide/subdivide.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::subdivide_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, int32_t levels, doc_history::doc_step* step, subdivide_totals& out, base::text& problem ) {

	out = subdivide_totals ( );

	if ( levels < 1 || levels > assets::subdivide_level_limit ) {

		problem = base::text ( L"levels must be 1, 2 or 3" );

		return false;

	}

	int32_t control = assets::control_block ( doc );

	if ( control < 0 ) {

		problem = base::text ( L"the model has no control block" );

		return false;

	}

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( int32_t level = 0; level < levels; level++ ) {

		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

			problem = base::text ( L"no such draw call" );

			return false;

		}

		const assets::topology_call& target = calls [ static_cast < size_t > ( call ) ];

		if ( target.meshlets || target.morphs ) {

			problem = base::text ( target.meshlets ? L"meshlet draw calls cannot take new vertices" : L"morph meshes cannot take new vertices" );

			return false;

		}

		assets::topology_mesh current;
		assets::topology_edit edit;
		assets::subdivide_report report;
		base::list < int32_t > blocks;
		base::list < int32_t > written;

		if ( !assets::read_topology_mesh ( doc, target, current ) || !assets::loop_subdivide ( current, edit, report, problem ) || !assets::topology_blocks ( doc, target, blocks ) )
			return false;

		if ( step ) {

			bool tree_known = false;

			for ( const doc_history::doc_tree& tree : step->trees )
				tree_known = tree_known || tree.block == target.data_block;

			if ( !tree_known ) {

				doc_history::doc_tree& made = step->trees.emplace ( );

				made.block = target.data_block;
				made.before = doc.blocks [ static_cast < size_t > ( target.data_block ) ].tree;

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

		if ( !assets::apply_topology ( doc, target, edit, written, problem ) )
			return false;

		if ( level == 0 )
			out.triangles_before = report.triangles_before;

		out.triangles_after = report.triangles_after;
		out.vertices_added += report.vertices_added;
		out.open_edges = report.open_edges;
		out.corners = report.corners;
		out.levels++;

		assets::read_topology_calls ( doc, mesh, calls );

		if ( call < calls.count ( ) ) {

			assets::topology_mesh after;
			base::list < uint8_t > fresh;

			if ( assets::read_buffer_topology ( doc, mesh, calls [ static_cast < size_t > ( call ) ].vertex_buffer, after ) ) {

				fresh.fill ( static_cast < size_t > ( after.vertex_count ), 0 );

				for ( int32_t v = current.vertex_count; v < after.vertex_count; v++ )
					fresh [ static_cast < size_t > ( v ) ] = 1;

				out.normals += assets::recompute_normals ( doc, calls [ static_cast < size_t > ( call ) ], fresh );

			}

		}

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

	}

	return true;

}

bool models::editor::model_subdivide ( int32_t mesh, int32_t call, int32_t levels, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	doc_history::doc_step step;
	subdivide_totals totals;
	base::text problem;

	if ( !subdivide_doc ( model, mesh, call, levels, &step, totals, problem ) ) {

		note.add ( L"Cannot subdivide: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Subdivided mesh " ).number ( mesh ).add ( L" call " ).number ( call ).add ( L" " ).number ( totals.levels ).add ( totals.levels == 1 ? L" level: " : L" levels: " ).number ( totals.triangles_before ).add ( L" to " ).number ( totals.triangles_after ).add ( L" triangles, " ).number ( totals.vertices_added ).add ( L" vertices added, " ).number ( totals.open_edges ).add ( L" open edges and " ).number ( totals.corners ).add ( L" corners kept sharp, " ).number ( totals.normals ).add ( L" normals recomputed" );
	step.label = base::text ( base::writer ( ).add ( L"Subdivide mesh " ).number ( mesh ).add ( L" call " ).number ( call ).add ( L" x" ).number ( totals.levels ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}