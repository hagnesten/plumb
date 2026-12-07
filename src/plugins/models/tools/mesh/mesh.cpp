#include "plugins/models/tools/mesh/mesh.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::transform_mesh_doc ( assets::editable_doc& doc, int32_t mesh, const float* offset, float scale, doc_history::doc_step* step ) {

	base::list < assets::mesh_vertex_data > buffers;

	if ( !assets::read_mesh_vertices ( doc, mesh, buffers ) || buffers.empty ( ) )
		return false;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int32_t seen = 0;

	for ( const assets::mesh_vertex_data& data : buffers ) {

		for ( int32_t v = 0; v < data.count; v++ ) {

			float position [ 3 ] = { };

			if ( !assets::mesh_position ( data, v, position ) )
				break;

			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], position [ k ] );
				high [ k ] = base::max ( high [ k ], position [ k ] );

			}

			seen++;

		}

	}

	if ( !seen )
		return false;

	int32_t control = assets::control_block ( doc );

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( assets::mesh_vertex_data& data : buffers ) {

		if ( data.position_offset < 0 )
			continue;

		if ( step ) {

			doc_history::doc_raw& raw = step->raws.emplace ( );

			raw.block = data.block;
			raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

		for ( int32_t v = 0; v < data.count; v++ ) {

			float position [ 3 ] = { };

			if ( !assets::mesh_position ( data, v, position ) )
				break;

			for ( int32_t k = 0; k < 3; k++ ) {

				float center = ( low [ k ] + high [ k ] ) * 0.5f;

				position [ k ] = center + ( position [ k ] - center ) * scale + offset [ k ];

			}

			assets::set_mesh_position ( data, v, position );

		}

		assets::store_mesh_vertices ( doc, data );

		if ( step )
			step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

	}

	if ( step )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return true;

}

int32_t models::editor::model_mesh_number ( int32_t row ) const {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::MESH )
		return -1;

	int32_t number = 0;

	for ( int32_t r = 0; r < row; r++ )
		number += model_outline [ static_cast < size_t > ( r ) ].kind == assets::outline_kind::MESH ? 1 : 0;

	return number;

}

float models::editor::draw_mesh_tools ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect field ( left, y + row_h + 2.0f, right - left - 30.0f, 24.0f );

	c.text ( L"Move and scale this mesh: x y z in Source units, then scale", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );

	bool entered = text_field ( make_id ( "model_mesh_move" ), model_mesh_field, field, L"0 0 4 1.5", icons::EXPORT, render::font::MONO );

	if ( icon_button ( make_id ( "model_mesh_apply" ), math::vec2 ( right - 12.0f, field.center ( ).y ), 22.0f, icons::CHECK, 11.0f, L"Apply as one undo step" ) || entered ) {

		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };
		const wchar_t* at = model_mesh_field.text;

		for ( int32_t k = 0; k < 4 && at && *at; k++ ) {

			wchar_t part [ 32 ] = { };
			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				part [ n++ ] = *at++;

			if ( part [ 0 ] )
				base::parse_real ( part, values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		model_transform_mesh ( model_mesh_number ( outline_pick ), offset, static_cast < float > ( values [ 3 ] ) );

	}

	return field.bottom ( ) + 12.0f;

}

bool models::editor::model_transform_mesh ( int32_t mesh, const float* offset, float scale ) {

	doc_history::doc_step step;

	if ( !transform_mesh_doc ( model, mesh, offset, scale, &step ) )
		return false;

	base::writer label;

	label.add ( L"Transform mesh " ).number ( mesh );
	step.label = base::text ( label.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}