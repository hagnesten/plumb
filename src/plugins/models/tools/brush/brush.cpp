#include "plugins/models/tools/brush/brush.h"
#include "plugins/models/tools/weights/weights.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/writer/writer.h"

float models::brush_falloff ( float distance, float radius ) {

	if ( radius <= 0.0f || distance >= radius )
		return 0.0f;

	float t = distance / radius;
	float k = 1.0f - t * t;

	return k * k;

}

int32_t models::paint_weights ( const assets::model_mesh& mesh, const float* center, float radius, int32_t bone, float strength, bool subtract, base::list < assets::vertex_weights >& values, base::list < int32_t >& touched ) {

	touched.clear ( );

	if ( !mesh.skinned || bone < 0 || bone >= mesh.bones.count ( ) || radius <= 0.0f || values.count ( ) != mesh.vertices.count ( ) )
		return 0;

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

		const float* p = mesh.vertices [ static_cast < size_t > ( v ) ].position;
		float dx = p [ 0 ] - center [ 0 ];
		float dy = p [ 1 ] - center [ 1 ];
		float dz = p [ 2 ] - center [ 2 ];
		float falloff = brush_falloff ( math::sqrt ( dx * dx + dy * dy + dz * dz ), radius );

		if ( falloff <= 0.0f )
			continue;

		assets::add_weight ( values [ static_cast < size_t > ( v ) ], bone, ( subtract ? -strength : strength ) * falloff );
		touched.push ( v );

	}

	return touched.count ( );

}

void models::merge_touched ( base::list < int32_t >& into, const base::list < int32_t >& more ) {

	for ( int32_t v : more )
		into.push ( v );

	base::sort ( into.data ( ), into.count ( ), [ ] ( int32_t a, int32_t b ) { return a < b; } );

	int32_t kept = 0;

	for ( int32_t i = 0; i < into.count ( ); i++ )
		if ( i == 0 || into [ static_cast < size_t > ( i ) ] != into [ static_cast < size_t > ( kept - 1 ) ] )
			into [ static_cast < size_t > ( kept++ ) ] = into [ static_cast < size_t > ( i ) ];

	into.resize ( static_cast < size_t > ( kept ) );

}

void models::show_weights ( assets::model_mesh& mesh, const base::list < assets::vertex_weights >& values, const base::list < int32_t >& touched ) {

	for ( int32_t v : touched ) {

		if ( v < 0 || v >= mesh.vertices.count ( ) || v >= values.count ( ) )
			continue;

		assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
		const assets::vertex_weights& value = values [ static_cast < size_t > ( v ) ];

		for ( int32_t k = 0; k < assets::weight_slots; k++ ) {

			vertex.bones [ k ] = static_cast < uint16_t > ( value.bones [ k ] >= 0 ? value.bones [ k ] : 0 );
			vertex.weights [ k ] = value.bones [ k ] >= 0 ? value.weights [ k ] : 0.0f;

		}

	}

}

bool models::editor::model_brush_dab ( math::vec2 at, math::rect view, bool subtract ) {

	if ( outline_pick < 0 || outline_pick >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( outline_pick ) ].kind != assets::outline_kind::BONE || !model_mesh.skinned )
		return false;

	int32_t best = -1;
	float best_distance = brush_radius_pixels;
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

	const float* center = model_mesh.vertices [ static_cast < size_t > ( best ) ].position;
	float depth = math::sqrt ( ( eye [ 0 ] - center [ 0 ] ) * ( eye [ 0 ] - center [ 0 ] ) + ( eye [ 1 ] - center [ 1 ] ) * ( eye [ 1 ] - center [ 1 ] ) + ( eye [ 2 ] - center [ 2 ] ) * ( eye [ 2 ] - center [ 2 ] ) );
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float radius = 2.0f * depth * half_sine / base::max ( half_cosine, 0.01f ) * brush_radius_pixels / base::max ( view.h, 1.0f );
	base::list < int32_t > touched;

	if ( !model_brush_stroke ) {

		read_mesh_weights ( model_mesh, model_brush_values );
		model_brush_touched.clear ( );
		model_brush_stroke = true;

	}

	if ( paint_weights ( model_mesh, center, radius, static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ), brush_strength, subtract, model_brush_values, touched ) <= 0 )
		return false;

	merge_touched ( model_brush_touched, touched );
	show_weights ( model_mesh, model_brush_values, touched );
	redraw ( 2 );

	return true;

}

int32_t models::editor::model_brush_finish ( base::writer& note ) {

	if ( !model_brush_stroke )
		return 0;

	model_brush_stroke = false;

	if ( model_brush_touched.empty ( ) || !model_refresh_spans ( ) )
		return 0;

	doc_history::doc_step step;
	int32_t written = write_weights_doc ( model, model_spans, model_brush_touched, model_brush_values, &step );

	model_brush_touched.clear ( );

	if ( written <= 0 ) {

		model_rebuild ( );

		return 0;

	}

	note.add ( L"Painted weights on " ).number ( written ).add ( L" vertices" );

	if ( outline_pick >= 0 && outline_pick < model_outline.count ( ) )
		note.add ( L" for " ).add ( model_outline [ static_cast < size_t > ( outline_pick ) ].name.get ( ) );

	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return written;

}

int32_t models::editor::model_brush_at ( int32_t bone, int32_t vertex, float radius, float strength, bool subtract, base::writer& note ) {

	if ( !model_open || !model_mesh.skinned || bone < 0 || bone >= model_mesh.bones.count ( ) || vertex < 0 || vertex >= model_mesh.vertices.count ( ) ) {

		note.add ( L"The brush needs a skinned model, a bone and a vertex number." );

		return 0;

	}

	base::list < assets::vertex_weights > values;
	base::list < int32_t > touched;
	float center [ 3 ] = { model_mesh.vertices [ static_cast < size_t > ( vertex ) ].position [ 0 ], model_mesh.vertices [ static_cast < size_t > ( vertex ) ].position [ 1 ], model_mesh.vertices [ static_cast < size_t > ( vertex ) ].position [ 2 ] };

	read_mesh_weights ( model_mesh, values );

	if ( paint_weights ( model_mesh, center, radius, bone, strength, subtract, values, touched ) <= 0 || !model_refresh_spans ( ) ) {

		note.add ( L"No vertex is inside the brush." );

		return 0;

	}

	doc_history::doc_step step;
	int32_t written = write_weights_doc ( model, model_spans, touched, values, &step );

	if ( written <= 0 ) {

		note.add ( L"No vertex weights changed." );

		return 0;

	}

	note.add ( L"Painted weights on " ).number ( written ).add ( L" vertices for " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return written;

}