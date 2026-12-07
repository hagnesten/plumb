#include "plugins/models/views/selection/selection.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/models/tools/skin/skin.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::draw_selection_marks ( math::rect view ) {

	if ( model_selection.empty ( ) )
		return;

	plugin::painter& c = paint ( );
	bool posed = model_animating ( ) && model_skinned.count ( ) == model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;
	int32_t step = base::max ( 1, model_selection.count ( ) / selection_draw_limit );

	c.push_clip ( view );

	for ( int32_t k = 0; k < model_selection.count ( ); k += step ) {

		int32_t v = model_selection [ static_cast < size_t > ( k ) ];

		if ( v < 0 || v >= model_mesh.vertices.count ( ) )
			continue;

		const float* position = posed ? model_skinned.data ( ) + static_cast < size_t > ( v ) * stage::mesh_vertex_floats : model_mesh.vertices [ static_cast < size_t > ( v ) ].position;
		math::vec2 at;

		if ( stage::project_point ( model_frame, view, position, at ) )
			c.fill ( math::rect ( at.x - 1.5f, at.y - 1.5f, 3.0f, 3.0f ), 0.0f, ink ( tone::ACCENT ) );

	}

	c.pop_clip ( );

}

void models::editor::draw_weight_marks ( math::rect view ) {

	if ( outline_pick < 0 || outline_pick >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( outline_pick ) ].kind != assets::outline_kind::BONE )
		return;

	plugin::painter& c = paint ( );
	int32_t bone = static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat );
	bool posed = model_animating ( ) && model_skinned.count ( ) == model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;
	int32_t step = base::max ( 1, model_mesh.vertices.count ( ) / weight_draw_limit );
	render::color accent = ink ( tone::ACCENT );

	c.push_clip ( view );

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v += step ) {

		const assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];
		float weight = 0.0f;

		for ( int32_t k = 0; k < 4; k++ )
			if ( vertex.bones [ k ] == bone )
				weight += vertex.weights [ k ];

		if ( weight < 0.01f )
			continue;

		const float* position = posed ? model_skinned.data ( ) + static_cast < size_t > ( v ) * stage::mesh_vertex_floats : vertex.position;
		math::vec2 at;

		if ( !stage::project_point ( model_frame, view, position, at ) )
			continue;

		render::color tint = accent;

		tint.a = 0.2f + 0.8f * base::min ( weight, 1.0f );
		c.fill ( math::rect ( at.x - 1.5f, at.y - 1.5f, 3.0f, 3.0f ), 0.0f, tint );

	}

	c.pop_clip ( );

}

void models::editor::draw_selection_tools ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 10.0f;
	base::writer title;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	title.number ( model_selection.count ( ) ).add ( model_selection.count ( ) == 1 ? L" vertex selected" : L" vertices selected" );
	c.text ( title.text ( ), render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 110.0f );

	if ( icon_button ( make_id ( "model_select_clear" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Clear the selection" ) ) {

		model_selection.clear ( );
		redraw ( 2 );

		return;

	}

	if ( icon_button ( make_id ( "model_select_grow" ), math::vec2 ( right - 36.0f, y + row_h * 0.5f ), 22.0f, icons::ADD, 10.0f, L"Grow the selection by the triangles it touches" ) )
		model_grow_selection ( );

	if ( icon_button ( make_id ( "model_delete_faces" ), math::vec2 ( right - 62.0f, y + row_h * 0.5f ), 22.0f, icons::REMOVE, 10.0f, L"Delete the faces whose corners are all selected" ) )
		model_delete_faces ( );

	bool bone_picked = outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::BONE;

	if ( bone_picked && icon_button ( make_id ( "model_bind" ), math::vec2 ( right - 88.0f, y + row_h * 0.5f ), 22.0f, icons::PERSON, 10.0f, L"Bind the selected vertices fully to the picked bone" ) )
		model_bind_selection ( static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ) );

	y += row_h + 4.0f;
	c.text ( L"Move: x y z in Source units, then scale about their center", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	math::rect field ( left, y, right - left - 30.0f, 24.0f );
	bool entered = text_field ( make_id ( "model_selection_move" ), model_selection_field, field, L"0 0 1 1", icons::EXPORT, render::font::MONO );

	if ( icon_button ( make_id ( "model_selection_apply" ), math::vec2 ( right - 12.0f, field.center ( ).y ), 22.0f, icons::CHECK, 11.0f, L"Move the selected vertices as one undo step" ) || entered ) {

		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };
		const wchar_t* at = model_selection_field.text;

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

		model_move_selection ( offset, static_cast < float > ( values [ 3 ] ) );

	}

}