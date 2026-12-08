#include "plugins/models/tools/geometry/geometry.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::geometry_op_names [ geometry_op_count ] = { L"extrude", L"inset", L"bevel", L"split", L"weld", L"mirror", L"bridge", L"flip", L"normals" };

int32_t models::geometry_op_index ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < geometry_op_count; k++ )
		if ( base::same_text ( name, geometry_op_names [ k ] ) )
			return k;

	return -1;

}

int32_t models::run_geometry_op ( int32_t op, const assets::topology_mesh& mesh, const geometry_target& target, float amount, float depth, assets::topology_edit& out, base::text& problem ) {

	switch ( op ) {

		case 0:
			return assets::extrude_faces ( mesh, target.faces, amount, 0.0f, true, out );

		case 1:
			return assets::extrude_faces ( mesh, target.faces, 0.0f, amount, true, out );

		case 2:
			return assets::extrude_faces ( mesh, target.faces, depth, amount, true, out );

		case 3:
			return assets::extrude_faces ( mesh, target.faces, 0.0f, 0.0f, false, out );

		case 4:
			return assets::weld_vertices ( mesh, target.vertices, amount, out );

		case 5:
			return assets::mirror_faces ( mesh, static_cast < int32_t > ( amount ), out );

		case 6:
			return assets::bridge_faces ( mesh, target.faces, out, problem );

		case 7:
			return assets::flip_faces ( mesh, target.faces, out );

		default:
			return 0;

	}

}

int32_t models::geometry_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t op, float amount, float depth, doc_history::doc_step* step, base::list < geometry_added >& added, base::text& problem ) {

	added.clear ( );
	problem = base::text ( );

	if ( op < 0 || op >= geometry_op_count || selection.empty ( ) )
		return 0;

	bool by_vertex = op == 4 || op == 5 || op == geometry_normals_op;
	int32_t meshes = assets::embedded_mesh_count ( doc );
	base::list < geometry_target > targets;

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, m, calls ) )
			continue;

		for ( int32_t c = 0; c < calls.count ( ); c++ ) {

			const assets::topology_call& call = calls [ static_cast < size_t > ( c ) ];
			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == call.vertex_buffer )
					span = &candidate;

			if ( !span )
				continue;

			geometry_target target;
			assets::topology_mesh mesh;
			bool any = false;

			target.mesh = m;
			target.call = c;
			target.vertices.fill ( static_cast < size_t > ( span->count ), 0 );

			for ( int32_t index : selection ) {

				if ( index < span->first || index >= span->first + span->count )
					continue;

				target.vertices [ static_cast < size_t > ( index - span->first ) ] = 1;

			}

			if ( !assets::read_topology_mesh ( doc, call, mesh ) )
				continue;

			int32_t face_count = mesh.triangles.count ( ) / 3;

			for ( int32_t f = 0; f < face_count; f++ ) {

				bool all = true;
				bool some = false;

				for ( int32_t k = 0; k < 3; k++ ) {

					uint32_t corner = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];
					bool marked = corner < static_cast < uint32_t > ( target.vertices.count ( ) ) && target.vertices [ corner ];

					all = all && marked;
					some = some || marked;

				}

				target.faces.push ( all ? 1 : 0 );
				any = any || ( by_vertex ? some : all );

			}

			if ( any )
				targets.push ( static_cast < geometry_target&& > ( target ) );

		}

	}

	if ( targets.empty ( ) ) {

		problem = base::text ( by_vertex ? L"no selected vertex is drawn by any draw call" : L"no face has all three corners selected" );

		return 0;

	}

	int32_t control = assets::control_block ( doc );
	int32_t total = 0;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( const geometry_target& target : targets ) {

		base::list < assets::topology_call > calls;
		assets::topology_mesh mesh;
		assets::topology_edit edit;
		base::list < int32_t > blocks;
		base::list < int32_t > touched;

		if ( !assets::read_topology_calls ( doc, target.mesh, calls ) || target.call >= calls.count ( ) )
			continue;

		const assets::topology_call call = calls [ static_cast < size_t > ( target.call ) ];

		if ( !assets::read_topology_mesh ( doc, call, mesh ) )
			continue;

		int32_t result = op == geometry_normals_op ? 1 : run_geometry_op ( op, mesh, target, amount, depth, edit, problem );

		if ( result <= 0 || !assets::topology_blocks ( doc, call, blocks ) )
			continue;

		if ( step ) {

			for ( int32_t block : blocks ) {

				bool seen = false;

				for ( const doc_history::doc_raw& raw : step->raws )
					seen = seen || raw.block == block;

				if ( seen )
					continue;

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = block;
				raw.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

			}

			bool tree_seen = false;

			for ( const doc_history::doc_tree& tree : step->trees )
				tree_seen = tree_seen || tree.block == call.data_block;

			if ( !tree_seen ) {

				doc_history::doc_tree& tree = step->trees.emplace ( );

				tree.block = call.data_block;
				tree.before = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;

			}

		}

		if ( op == geometry_normals_op ) {

			int32_t written = assets::recompute_normals ( doc, call, target.vertices );

			if ( written <= 0 )
				problem = base::text ( L"the selected vertices have no normals this editor can write" );

			total += written;

			continue;

		}

		if ( !assets::apply_topology ( doc, call, edit, touched, problem ) )
			continue;

		if ( op != 3 && op != 4 && op != 7 ) {

			base::list < assets::topology_call > fresh_calls;
			base::list < uint8_t > which;

			which.fill ( static_cast < size_t > ( mesh.vertex_count + edit.sources.count ( ) ), 0 );

			for ( int32_t v = mesh.vertex_count; v < which.count ( ); v++ )
				which [ static_cast < size_t > ( v ) ] = 1;

			for ( int32_t v = 0; op == 6 && v < target.vertices.count ( ); v++ )
				which [ static_cast < size_t > ( v ) ] = target.vertices [ static_cast < size_t > ( v ) ];

			if ( assets::read_topology_calls ( doc, target.mesh, fresh_calls ) && target.call < fresh_calls.count ( ) )
				assets::recompute_normals ( doc, fresh_calls [ static_cast < size_t > ( target.call ) ], which );

		}

		if ( !edit.sources.empty ( ) ) {

			geometry_added& made = added.emplace ( );

			made.mesh = target.mesh;
			made.buffer = call.vertex_buffer;
			made.first = mesh.vertex_count;
			made.count = edit.sources.count ( );

		}

		total += result;

	}

	if ( step ) {

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	return total;

}

int32_t models::editor::model_geometry_op ( const wchar_t* name, float amount, float depth, base::writer& note ) {

	int32_t op = geometry_op_index ( name );

	if ( op < 0 ) {

		note.add ( L"Unknown geometry operation " ).add ( name ? name : L"" ).add ( L"; use extrude, inset, bevel, split, weld, mirror, bridge or flip." );

		return 0;

	}

	if ( !model_open || model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return 0;

	}

	doc_history::doc_step step;
	base::list < geometry_added > added;
	base::text problem;
	int32_t done = geometry_doc ( model, model_spans, model_selection, op, amount, depth, &step, added, problem );

	if ( done <= 0 ) {

		note.add ( L"Nothing changed" ).add ( problem.get ( ) && *problem.get ( ) ? L": " : L"." ).add ( problem.get ( ) && *problem.get ( ) ? problem.get ( ) : L"" );

		return 0;

	}

	base::writer label;
	wchar_t verb [ 16 ] = { };

	base::copy_text ( geometry_op_names [ op ], verb, 16 );
	verb [ 0 ] = static_cast < wchar_t > ( verb [ 0 ] - L'a' + L'A' );
	label.add ( verb ).add ( L" (" ).number ( done ).add ( L")" );
	step.label = base::text ( label.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	int32_t vertices = 0;

	for ( const geometry_added& item : added )
		vertices += item.count;

	if ( !added.empty ( ) && model_refresh_spans ( ) ) {

		model_selection.clear ( );

		for ( const geometry_added& item : added )
			for ( const vertex_span& span : model_spans )
				if ( span.mesh == item.mesh && span.buffer == item.buffer )
					for ( int32_t k = 0; k < item.count; k++ )
						model_selection.push ( span.first + item.first + k );

	}

	note.add ( label.text ( ) ).add ( L": " ).number ( vertices ).add ( L" new vertices" );

	if ( problem.get ( ) && *problem.get ( ) )
		note.add ( L"; " ).add ( problem.get ( ) );

	redraw ( 2 );

	return done;

}