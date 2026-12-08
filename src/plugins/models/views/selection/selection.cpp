#include "plugins/models/views/selection/selection.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/models/tools/skin/skin.h"
#include "plugins/models/tools/geometry/geometry.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::draw_selection_marks ( math::rect view ) {

	if ( model_selection.empty ( ) )
		return;

	plugin::painter& c = paint ( );
	bool posed = ( model_animating ( ) || model_ik_active ) && model_skinned.count ( ) >= model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;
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
	bool posed = ( model_animating ( ) || model_ik_active ) && model_skinned.count ( ) >= model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;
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

	y = field.bottom ( ) + 8.0f;
	c.text ( bone_picked ? L"Weights: amount or source mesh, then an edit" : L"Weights: pick a bone to add, subtract or set", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	math::rect amount_area ( left, y, 72.0f, 24.0f );

	text_field ( make_id ( "model_weight_amount" ), model_weight_field, amount_area, L"0.25", icons::EXPORT, render::font::MONO );

	const uint32_t weight_icons [ 8 ] = { icons::ADD, icons::REMOVE, icons::PIN, icons::WRAP, icons::GAUGE, icons::SWITCH, icons::BOLT, icons::COPY };
	const wchar_t* weight_tips [ 8 ] = { L"Add the amount to the picked bone's weight", L"Subtract the amount from the picked bone's weight", L"Set the picked bone's weight to the amount", L"Smooth with triangle neighbors", L"Normalize to four bones summing to one", L"Mirror from the other side, left and right bones swapped", L"Auto-weight from the distance to each deforming bone", L"Transfer from the nearest vertex of the mesh number in the field" };
	const char* weight_ids [ 8 ] = { "model_weight_add", "model_weight_subtract", "model_weight_set", "model_weight_smooth", "model_weight_normalize", "model_weight_mirror", "model_weight_auto", "model_weight_transfer" };
	float x = amount_area.right ( ) + 18.0f;

	for ( int32_t k = 0; k < 8; k++ ) {

		bool needs_bone = k <= 2;

		if ( needs_bone && !bone_picked )
			continue;

		if ( x > right - 8.0f )
			break;

		if ( icon_button ( make_id ( weight_ids [ k ] ), math::vec2 ( x, amount_area.center ( ).y ), 22.0f, weight_icons [ k ], 10.0f, weight_tips [ k ] ) ) {

			double amount = k == 7 ? 0.0 : 0.25;
			base::writer note;

			if ( model_weight_field.text [ 0 ] )
				base::parse_real ( model_weight_field.text, amount );

			model_weight_op ( k, bone_picked ? static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ) : -1, static_cast < float > ( amount ), static_cast < int32_t > ( amount ), note );
			model_save_note = base::text ( note.text ( ) );

		}

		x += 26.0f;

	}

	y = amount_area.bottom ( ) + 8.0f;
	c.text ( L"Geometry: amount (units, fraction or axis), then an edit", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	math::rect geometry_area ( left, y, 72.0f, 24.0f );

	text_field ( make_id ( "model_geometry_amount" ), model_geometry_field, geometry_area, L"2", icons::EXPORT, render::font::MONO );

	const uint32_t geometry_icons [ geometry_op_count ] = { icons::ARROW_UP, icons::BACK_TO_WINDOW, icons::LAYERS, icons::COPY, icons::LINK, icons::SWITCH, icons::BRANCH, icons::ROTATE, icons::SUN };
	const wchar_t* geometry_tips [ geometry_op_count ] = { L"Extrude the selected faces outward by the amount, with side walls", L"Inset the selected faces: pull their border in by the fraction", L"Bevel: inset by the fraction, then raise by one unit", L"Split the selected faces off onto their own vertices", L"Weld selected vertices closer than the amount", L"Mirror the selected draw calls across axis 0, 1 or 2", L"Bridge two selected face groups with a tube", L"Flip the winding of the selected faces", L"Recompute smooth normals and tangents of the selected vertices" };
	const char* geometry_ids [ geometry_op_count ] = { "model_geometry_extrude", "model_geometry_inset", "model_geometry_bevel", "model_geometry_split", "model_geometry_weld", "model_geometry_mirror", "model_geometry_bridge", "model_geometry_flip", "model_geometry_normals" };
	const double geometry_defaults [ geometry_op_count ] = { 2.0, 0.25, 0.25, 0.0, 0.01, 1.0, 0.0, 0.0, 0.0 };

	x = geometry_area.right ( ) + 18.0f;

	for ( int32_t k = 0; k < geometry_op_count && x <= right - 8.0f; k++ ) {

		if ( icon_button ( make_id ( geometry_ids [ k ] ), math::vec2 ( x, geometry_area.center ( ).y ), 22.0f, geometry_icons [ k ], 10.0f, geometry_tips [ k ] ) ) {

			double amount = geometry_defaults [ k ];
			base::writer note;

			if ( model_geometry_field.text [ 0 ] )
				base::parse_real ( model_geometry_field.text, amount );

			model_geometry_op ( geometry_op_names [ k ], static_cast < float > ( amount ), 1.0f, note );
			model_save_note = base::text ( note.text ( ) );

		}

		x += 26.0f;

	}

}