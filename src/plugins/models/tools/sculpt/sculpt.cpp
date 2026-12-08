#include "plugins/models/tools/sculpt/sculpt.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::parse_sculpt_points ( const wchar_t* text, base::list < float >& out ) {

	out.clear ( );

	if ( !text )
		return false;

	const wchar_t* at = text;

	while ( *at ) {

		while ( *at == L' ' || *at == L',' || *at == L';' || *at == L'\t' || *at == L'\n' || *at == L'\r' )
			at++;

		if ( !*at )
			break;

		wchar_t word [ 48 ] = { };
		int32_t length = 0;

		while ( *at && *at != L' ' && *at != L',' && *at != L';' && *at != L'\t' && *at != L'\n' && *at != L'\r' ) {

			if ( length < 47 )
				word [ length++ ] = *at;

			at++;

		}

		double value = 0.0;

		if ( !base::parse_real ( word, value ) )
			return false;

		out.push ( static_cast < float > ( value ) );

	}

	return out.count ( ) >= 3 && out.count ( ) % 3 == 0;

}

bool models::sculpt_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const base::list < float >& points, const assets::sculpt_settings& settings, doc_history::doc_step* step, sculpt_totals& out, base::text& problem ) {

	out = sculpt_totals ( );

	base::list < assets::topology_call > calls;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

		problem = base::text ( L"no such draw call" );

		return false;

	}

	const assets::topology_call target = calls [ static_cast < size_t > ( call ) ];
	assets::topology_mesh current;
	base::list < float > moved;
	base::list < uint8_t > touched;
	assets::sculpt_report report;

	if ( !assets::read_topology_mesh ( doc, target, current ) ) {

		problem = base::text ( L"the draw call's vertices cannot be read" );

		return false;

	}

	if ( !assets::sculpt_stroke ( current, points, settings, moved, touched, report ) ) {

		problem = base::text ( L"the stroke has no points" );

		return false;

	}

	out.dabs = report.dabs;
	out.largest_move = report.largest_move;

	if ( !report.touched ) {

		problem = base::text ( L"the brush did not reach any vertex; put the stroke on the surface or widen the radius" );

		return false;

	}

	base::list < assets::mesh_vertex_data > vertex_list;

	if ( !assets::read_mesh_vertices ( doc, mesh, vertex_list ) ) {

		problem = base::text ( L"the vertex buffer cannot be read" );

		return false;

	}

	assets::mesh_vertex_data* data = nullptr;

	for ( assets::mesh_vertex_data& candidate : vertex_list )
		if ( candidate.buffer == target.vertex_buffer )
			data = &candidate;

	if ( !data ) {

		problem = base::text ( L"the draw call's vertex buffer is missing" );

		return false;

	}

	int32_t control = assets::control_block ( doc );

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_raw& raw = step->raws.emplace ( );

		raw.block = data->block;
		raw.before = doc.blocks [ static_cast < size_t > ( data->block ) ].raw;

	}

	for ( int32_t v = 0; v < data->count && v < touched.count ( ); v++ ) {

		if ( !touched [ static_cast < size_t > ( v ) ] )
			continue;

		assets::set_mesh_position ( *data, v, moved.data ( ) + static_cast < size_t > ( v ) * 3 );
		out.vertices++;

	}

	assets::store_mesh_vertices ( doc, *data );
	out.normals = assets::recompute_normals ( doc, target, touched );

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

	}

	return true;

}

bool models::editor::model_sculpt ( int32_t mesh, int32_t call, const wchar_t* brush, const wchar_t* points, float radius, float strength, const wchar_t* mirror, const wchar_t* delta, bool subtract, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	assets::sculpt_settings settings;
	base::list < float > stroke;
	base::list < float > moving;

	if ( !assets::parse_sculpt_brush ( brush, settings.brush ) ) {

		note.add ( L"Brushes: draw, clay, inflate, smooth, flatten, pinch, crease, grab, scrape, layer, blob." );

		return false;

	}

	if ( !parse_sculpt_points ( points, stroke ) ) {

		note.add ( L"Give the stroke as x y z points in model units, separated by spaces, commas or semicolons." );

		return false;

	}

	if ( settings.brush == assets::sculpt_brush::grab && ( !parse_sculpt_points ( delta, moving ) || moving.count ( ) != 3 ) ) {

		note.add ( L"The grab brush needs a delta of x y z units." );

		return false;

	}

	for ( int32_t k = 0; k < moving.count ( ) && k < 3; k++ )
		settings.delta [ k ] = moving [ static_cast < size_t > ( k ) ];

	settings.radius = radius;
	settings.strength = strength;
	settings.subtract = subtract;
	settings.mirror = mirror && *mirror ? ( mirror [ 0 ] == L'x' ? 0 : mirror [ 0 ] == L'y' ? 1 : mirror [ 0 ] == L'z' ? 2 : -1 ) : -1;

	doc_history::doc_step step;
	sculpt_totals totals;
	base::text problem;

	if ( !sculpt_doc ( model, mesh, call, stroke, settings, &step, totals, problem ) ) {

		note.add ( L"Cannot sculpt: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Sculpted " ).add ( brush ).add ( L" over " ).number ( totals.dabs ).add ( L" dabs: " ).number ( totals.vertices ).add ( L" vertices moved, the largest by " ).fixed ( totals.largest_move, 3 ).add ( L" units, " ).number ( totals.normals ).add ( L" normals recomputed" );
	step.label = base::text ( base::writer ( ).add ( L"Sculpt " ).add ( brush ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}