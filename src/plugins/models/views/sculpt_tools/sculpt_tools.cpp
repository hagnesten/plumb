#include "plugins/models/views/sculpt_tools/sculpt_tools.h"
#include "assets/sculpt/sculpt.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

const wchar_t* const models::sculpt_brush_tips [ 11 ] = {
	L"Draw: raise along the surface under the brush",
	L"Clay: build up to a raised plane, filling dips first",
	L"Inflate: push every vertex along its own normal",
	L"Smooth: relax toward the neighbours' average",
	L"Flatten: level onto the area's average plane",
	L"Pinch: pull the surface toward the stroke",
	L"Crease: cut a groove and pinch its sides",
	L"Grab: drag the area with the mouse",
	L"Scrape: shave off what sticks out above the plane",
	L"Layer: raise to one fixed height per stroke",
	L"Blob: swell into a ball around the brush"
};

void models::editor::draw_sculpt_tools ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 10.0f;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Sculpt", render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, 80.0f );
	c.text ( L"Drag on the mesh, Shift inverts", render::font::SMALL, math::vec2 ( left + 64.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - 94.0f );

	if ( icon_button ( make_id ( "model_sculpt_close" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Leave sculpt mode" ) ) {

		model_sculpt_on = false;
		redraw ( 2 );

		return;

	}

	y += row_h + 6.0f;

	int32_t columns = 6;
	float gap = 4.0f;
	float width = ( right - left - gap * static_cast < float > ( columns - 1 ) ) / static_cast < float > ( columns );

	for ( int32_t k = 0; k < assets::sculpt_brush_count; k++ ) {

		int32_t row = k / columns;
		int32_t column = k % columns;
		math::rect cell ( left + static_cast < float > ( column ) * ( width + gap ), y + static_cast < float > ( row ) * ( sculpt_brush_button_height + gap ), width, sculpt_brush_button_height );
		base::writer label;
		const wchar_t* name = assets::sculpt_brush_names [ k ];

		label.add ( static_cast < wchar_t > ( name [ 0 ] - L'a' + L'A' ) ).add ( name + 1 );

		if ( button ( make_id ( "model_sculpt_brush", k ), cell, label.text ( ), 0, model_sculpt_brush == k ) ) {

			model_sculpt_brush = k;
			redraw ( 2 );

		}

		if ( over ( cell ) )
			tip ( make_id ( "model_sculpt_brush_tip", k ), sculpt_brush_tips [ k ], cell );

	}

	y += ( sculpt_brush_button_height + gap ) * 2.0f + 6.0f;
	c.text ( L"Radius in pixels, strength 0 to 1, mirror", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	math::rect radius_area ( left, y, 64.0f, 24.0f );
	math::rect strength_area ( radius_area.right ( ) + 8.0f, y, 64.0f, 24.0f );

	text_field ( make_id ( "model_sculpt_radius" ), model_sculpt_radius_field, radius_area, L"36", icons::ZOOM_IN, render::font::MONO );
	text_field ( make_id ( "model_sculpt_strength" ), model_sculpt_strength_field, strength_area, L"0.5", icons::GAUGE, render::font::MONO );

	const wchar_t* axes [ 3 ] = { L"X", L"Y", L"Z" };
	const wchar_t* axis_tips [ 3 ] = { L"Mirror every dab across the x plane (front and back)", L"Mirror every dab across the y plane (left and right)", L"Mirror every dab across the z plane (top and bottom)" };
	float x = strength_area.right ( ) + 12.0f;

	for ( int32_t k = 0; k < 3 && x + 28.0f <= right; k++ ) {

		math::rect cell ( x, y, 28.0f, 24.0f );

		if ( button ( make_id ( "model_sculpt_mirror", k ), cell, axes [ k ], 0, model_sculpt_mirror == k ) ) {

			model_sculpt_mirror = model_sculpt_mirror == k ? -1 : k;
			redraw ( 2 );

		}

		if ( over ( cell ) )
			tip ( make_id ( "model_sculpt_mirror_tip", k ), axis_tips [ k ], cell );

		x += 32.0f;

	}

}