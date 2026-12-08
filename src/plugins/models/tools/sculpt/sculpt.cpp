#include "plugins/models/tools/sculpt/sculpt.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/mesh_import/mesh_import.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "base/math/math.h"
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

bool models::editor::model_sculpt_dab ( math::vec2 at, math::rect view, bool invert ) {

	if ( !model_open || model_mesh.vertices.empty ( ) )
		return false;

	float radius_pixels = 36.0f;
	double field_value = 0.0;

	if ( model_sculpt_radius_field.text [ 0 ] && base::parse_real ( model_sculpt_radius_field.text, field_value ) && field_value > 2.0 )
		radius_pixels = static_cast < float > ( field_value );

	int32_t best = -1;
	float best_distance = radius_pixels;
	float eye [ 3 ] = { };
	float matrix [ 16 ] = { };

	render::orbit_matrix ( model_camera, view.w / base::max ( view.h, 1.0f ), 1.0f, 100000.0f, matrix, eye );

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

		const assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];
		math::vec2 screen;

		if ( !stage::project_point ( model_frame, view, vertex.position, screen ) )
			continue;

		float facing = ( eye [ 0 ] - vertex.position [ 0 ] ) * vertex.normal [ 0 ] + ( eye [ 1 ] - vertex.position [ 1 ] ) * vertex.normal [ 1 ] + ( eye [ 2 ] - vertex.position [ 2 ] ) * vertex.normal [ 2 ];
		float d = math::sqrt ( ( screen.x - at.x ) * ( screen.x - at.x ) + ( screen.y - at.y ) * ( screen.y - at.y ) );

		if ( facing > 0.0f && d < best_distance ) {

			best_distance = d;
			best = v;

		}

	}

	if ( best < 0 )
		return false;

	const float* picked = model_mesh.vertices [ static_cast < size_t > ( best ) ].position;
	float depth = math::sqrt ( ( eye [ 0 ] - picked [ 0 ] ) * ( eye [ 0 ] - picked [ 0 ] ) + ( eye [ 1 ] - picked [ 1 ] ) * ( eye [ 1 ] - picked [ 1 ] ) + ( eye [ 2 ] - picked [ 2 ] ) * ( eye [ 2 ] - picked [ 2 ] ) );
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float radius = 2.0f * depth * half_sine / base::max ( half_cosine, 0.01f ) * radius_pixels / base::max ( view.h, 1.0f );

	if ( !model_sculpt_stroke ) {

		if ( !model_refresh_spans ( ) )
			return false;

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t local = -1;

		for ( const vertex_span& span : model_spans )
			if ( best >= span.first && best < span.first + span.count ) {

				mesh = span.mesh;
				buffer = span.buffer;
				local = best - span.first;

			}

		base::list < assets::topology_call > calls;

		if ( mesh < 0 || !assets::read_topology_calls ( model, mesh, calls ) )
			return false;

		int32_t call = -1;

		for ( int32_t c = 0; c < calls.count ( ) && call < 0; c++ ) {

			assets::topology_mesh probe;

			if ( calls [ static_cast < size_t > ( c ) ].vertex_buffer != buffer || calls [ static_cast < size_t > ( c ) ].meshlets || !assets::read_topology_mesh ( model, calls [ static_cast < size_t > ( c ) ], probe ) )
				continue;

			for ( uint32_t corner : probe.triangles )
				if ( static_cast < int32_t > ( corner ) == local )
					call = c;

		}

		base::list < assets::mesh_vertex_data > vertex_list;

		if ( call < 0 || !assets::read_mesh_vertices ( model, mesh, vertex_list ) )
			return false;

		model_sculpt_block = -1;

		for ( const assets::mesh_vertex_data& data : vertex_list )
			if ( data.buffer == buffer )
				model_sculpt_block = data.block;

		int32_t control = assets::control_block ( model );

		if ( model_sculpt_block < 0 || control < 0 )
			return false;

		model_sculpt_step = doc_history::doc_step ( );
		model_sculpt_step.block = control;
		model_sculpt_step.before = model.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_raw& raw = model_sculpt_step.raws.emplace ( );

		raw.block = model_sculpt_block;
		raw.before = model.blocks [ static_cast < size_t > ( model_sculpt_block ) ].raw;
		model_sculpt_mesh = mesh;
		model_sculpt_call = call;
		model_sculpt_dabs = 0;
		model_sculpt_stroke = true;

	}

	assets::sculpt_settings settings;
	base::list < float > points;
	float source [ 3 ];
	double strength = 0.5;

	assets::view_to_source ( picked, source );

	if ( model_sculpt_strength_field.text [ 0 ] )
		base::parse_real ( model_sculpt_strength_field.text, strength );

	settings.brush = static_cast < assets::sculpt_brush > ( base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) );
	settings.radius = radius;
	settings.strength = static_cast < float > ( base::clamp ( strength, 0.0, 1.0 ) );
	settings.mirror = model_sculpt_mirror;
	settings.subtract = invert;

	if ( settings.brush == assets::sculpt_brush::grab ) {

		if ( model_sculpt_dabs == 0 ) {

			model_sculpt_dabs = 1;

			return true;

		}

		float per_pixel = 2.0f * depth * half_sine / base::max ( half_cosine, 0.01f ) / base::max ( view.h, 1.0f );
		float yaw_sine = 0.0f;
		float yaw_cosine = 1.0f;
		float dx = ( at.x - model_sculpt_last.x ) * per_pixel;
		float dy = ( at.y - model_sculpt_last.y ) * per_pixel;

		math::sin_cos ( model_camera.yaw, yaw_sine, yaw_cosine );

		float moving_view [ 3 ] = { yaw_cosine * dx, -dy, -yaw_sine * dx };

		assets::view_to_source ( moving_view, settings.delta );

	}

	for ( int32_t k = 0; k < 3; k++ )
		points.push ( source [ k ] );

	sculpt_totals totals;
	base::text problem;

	if ( !sculpt_doc ( model, model_sculpt_mesh, model_sculpt_call, points, settings, nullptr, totals, problem ) )
		return false;

	model_sculpt_dabs += totals.dabs;
	model_rebuild ( );
	redraw ( 2 );

	return true;

}

int32_t models::editor::model_sculpt_finish ( base::writer& note ) {

	if ( !model_sculpt_stroke )
		return 0;

	model_sculpt_stroke = false;

	if ( !model_sculpt_dabs )
		return 0;

	model_sculpt_step.after = model.blocks [ static_cast < size_t > ( model_sculpt_step.block ) ].tree;

	for ( doc_history::doc_raw& raw : model_sculpt_step.raws )
		raw.after = model.blocks [ static_cast < size_t > ( raw.block ) ].raw;

	note.add ( L"Sculpted " ).add ( assets::sculpt_brush_names [ base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) ] ).add ( L" over " ).number ( model_sculpt_dabs ).add ( L" dabs on mesh " ).number ( model_sculpt_mesh ).add ( L" call " ).number ( model_sculpt_call );
	model_sculpt_step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( model_sculpt_step ) );
	model_sculpt_step = doc_history::doc_step ( );

	return model_sculpt_dabs;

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