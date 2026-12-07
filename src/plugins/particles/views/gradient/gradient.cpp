#include "plugins/particles/views/gradient/gradient.h"
#include "plugins/particles/views/color/color.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

int32_t particles::gradient_read ( const assets::kv3_tree& tree, int32_t stops, float ( *out ) [ 4 ], int32_t* items, int32_t room ) {

	int32_t count = 0;

	if ( stops < 0 || stops >= tree.items.count ( ) )
		return 0;

	for ( int32_t child : tree.items [ static_cast < size_t > ( stops ) ].children ) {

		const assets::kv3_item& stop = tree.items [ static_cast < size_t > ( child ) ];

		if ( count >= room )
			break;

		if ( !stop.alive || stop.kind != assets::kv3_kind::OBJECT )
			continue;

		int32_t color = assets::tree_child ( tree, child, L"m_Color" );

		out [ count ] [ 0 ] = static_cast < float > ( assets::tree_number ( tree, child, L"m_flPosition", 0.0 ) );

		for ( int32_t k = 0; k < 3; k++ ) {

			float channel = 255.0f;

			if ( color >= 0 && k < tree.items [ static_cast < size_t > ( color ) ].children.count ( ) ) {

				const assets::kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( color ) ].children [ static_cast < size_t > ( k ) ] ) ];

				if ( part.kind == assets::kv3_kind::INTEGER )
					channel = static_cast < float > ( part.integer );
				else if ( part.kind == assets::kv3_kind::REAL )
					channel = static_cast < float > ( part.real );

			}

			out [ count ] [ k + 1 ] = channel;

		}

		items [ count ] = child;
		count++;

	}

	return count;

}

void particles::gradient_color ( const float ( *stops ) [ 4 ], int32_t count, float t, float* out ) {

	int32_t left = -1;
	int32_t right = -1;

	for ( int32_t k = 0; k < count; k++ ) {

		if ( stops [ k ] [ 0 ] <= t && ( left < 0 || stops [ k ] [ 0 ] >= stops [ left ] [ 0 ] ) )
			left = k;

		if ( stops [ k ] [ 0 ] >= t && ( right < 0 || stops [ k ] [ 0 ] < stops [ right ] [ 0 ] ) )
			right = k;

	}

	if ( left < 0 )
		left = right;

	if ( right < 0 )
		right = left;

	if ( left < 0 ) {

		out [ 0 ] = out [ 1 ] = out [ 2 ] = 255.0f;

		return;

	}

	float span = stops [ right ] [ 0 ] - stops [ left ] [ 0 ];
	float mix = span > 1e-6f ? ( t - stops [ left ] [ 0 ] ) / span : 0.0f;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = stops [ left ] [ k + 1 ] + ( stops [ right ] [ k + 1 ] - stops [ left ] [ k + 1 ] ) * mix;

}

int32_t particles::gradient_add_stop ( assets::kv3_tree& tree, int32_t stops, float position, const float* rgb ) {

	int32_t channels = 4;
	int32_t place = 0;

	for ( int32_t child : tree.items [ static_cast < size_t > ( stops ) ].children ) {

		if ( !tree.items [ static_cast < size_t > ( child ) ].alive )
			continue;

		int32_t color = assets::tree_child ( tree, child, L"m_Color" );

		if ( color >= 0 )
			channels = tree.items [ static_cast < size_t > ( color ) ].children.count ( );

		if ( assets::tree_number ( tree, child, L"m_flPosition", 0.0 ) < static_cast < double > ( position ) )
			place = assets::tree_position ( tree, child ) + 1;

	}

	int32_t stop = assets::tree_add ( tree, stops, place, assets::kv3_kind::OBJECT, nullptr );
	int32_t color = 0;

	assets::tree_set_number ( tree, assets::tree_add ( tree, stop, -1, assets::kv3_kind::REAL, L"m_flPosition" ), static_cast < double > ( position ) );
	color = assets::tree_add ( tree, stop, -1, assets::kv3_kind::ARRAY, L"m_Color" );

	for ( int32_t k = 0; k < base::max ( channels, 3 ); k++ )
		assets::tree_set_number ( tree, assets::tree_add ( tree, color, -1, assets::kv3_kind::INTEGER, nullptr ), k < 3 ? static_cast < double > ( static_cast < int32_t > ( rgb [ k ] + 0.5f ) ) : 255.0 );

	return stop;

}

void particles::gradient_store_color ( assets::kv3_tree& tree, int32_t stop, const double* rgb ) {

	int32_t color = assets::tree_child ( tree, stop, L"m_Color" );

	if ( color < 0 )
		return;

	for ( int32_t k = 0; k < 3 && k < tree.items [ static_cast < size_t > ( color ) ].children.count ( ); k++ ) {

		int32_t part = tree.items [ static_cast < size_t > ( color ) ].children [ static_cast < size_t > ( k ) ];

		if ( tree.items [ static_cast < size_t > ( part ) ].kind == assets::kv3_kind::NONE )
			tree.items [ static_cast < size_t > ( part ) ].kind = assets::kv3_kind::INTEGER;

		assets::tree_set_number ( tree, part, static_cast < double > ( static_cast < int32_t > ( base::clamp ( rgb [ k ], 0.0, 255.0 ) + 0.5 ) ) );

	}

}

bool particles::editor::draw_editor_gradient ( assets::kv3_tree& tree, int32_t gradient, float left, float right, float& y ) {

	plugin::painter& c = paint ( );
	uint32_t gradient_id = tree.items [ static_cast < size_t > ( gradient ) ].id;
	bool linked = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	int32_t stops = assets::tree_child ( tree, gradient, L"m_Stops" );
	float values [ editor_stop_room ] [ 4 ] = { };
	int32_t items [ editor_stop_room ] = { };
	int32_t count = gradient_read ( tree, stops, values, items, editor_stop_room );
	float row_h = metric::list_row;

	if ( editor_stop_owner != gradient_id ) {

		editor_stop_owner = gradient_id;
		editor_stop = -1;

	}

	if ( count == 0 ) {

		c.text ( L"No colour stops yet", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

		if ( !linked && button ( make_id ( "editor_gradient_start", gradient_id ), math::rect ( right - 96.0f, y, 96.0f, row_h ), L"Add stops", icons::ADD, false ) ) {

			float white [ 3 ] = { 255.0f, 255.0f, 255.0f };
			float black [ 3 ] = { 0.0f, 0.0f, 0.0f };

			if ( stops < 0 )
				stops = assets::tree_add ( tree, gradient, -1, assets::kv3_kind::ARRAY, L"m_Stops" );

			gradient_add_stop ( tree, stops, 0.0f, white );
			gradient_add_stop ( tree, stops, 1.0f, black );
			editor_stop = 0;

			return true;

		}

		y += row_h + 4.0f;

		return false;

	}

	math::rect bar ( left + 5.0f, y, right - left - 10.0f, editor_gradient_height );
	float slice = bar.w / static_cast < float > ( editor_gradient_slices );

	for ( int32_t i = 0; i < editor_gradient_slices; i++ ) {

		float rgb [ 3 ] = { };

		gradient_color ( values, count, ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( editor_gradient_slices ), rgb );
		c.fill ( math::rect ( bar.x + static_cast < float > ( i ) * slice, bar.y, slice + 0.6f, bar.h ), 0.0f, render::color ( rgb [ 0 ] / 255.0f, rgb [ 1 ] / 255.0f, rgb [ 2 ] / 255.0f, 1.0f ) );

	}

	c.outline ( bar, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE_STRONG ) );

	math::rect zone ( left, y, right - left, editor_gradient_height + editor_stop_marker + 4.0f );
	uint64_t zone_id = make_id ( "editor_gradient_zone", gradient_id );
	widget& zone_state = state ( zone_id );
	int32_t hovered = -1;
	float nearest = 7.0f;
	bool changed = false;

	interact ( zone_id, zone, zone_state );

	for ( int32_t k = 0; k < count && over ( zone ); k++ ) {

		float distance = math::abs ( bar.x + values [ k ] [ 0 ] * bar.w - mouse.x );

		if ( distance < nearest ) {

			nearest = distance;
			hovered = k;

		}

	}

	float at = base::clamp ( ( mouse.x - bar.x ) / bar.w, 0.0f, 1.0f );

	if ( !linked && active_id ( ) == zone_id && press_event ) {

		if ( hovered >= 0 ) {

			editor_stop = hovered;
			editor_click_id = 0;

		} else if ( editor_click_id == zone_id && clock - editor_click_time < 0.35 && count < editor_stop_room ) {

			float rgb [ 3 ] = { };
			int32_t made = 0;

			gradient_color ( values, count, at, rgb );
			made = gradient_add_stop ( tree, stops, at, rgb );
			editor_stop = assets::tree_position ( tree, made );
			editor_click_id = 0;
			changed = true;

		} else {

			editor_click_id = zone_id;
			editor_click_time = clock;

		}

	}

	if ( !linked && !changed && active_id ( ) == zone_id && mouse_down && !press_event && editor_stop >= 0 && editor_stop < count ) {

		float position = static_cast < float > ( static_cast < int32_t > ( at * 1000.0f + 0.5f ) ) / 1000.0f;

		if ( position != values [ editor_stop ] [ 0 ] ) {

			assets::tree_set_number ( tree, assets::tree_child ( tree, items [ editor_stop ], L"m_flPosition" ), static_cast < double > ( position ) );
			values [ editor_stop ] [ 0 ] = position;
			changed = true;

		}

	}

	if ( hovered >= 0 || active_id ( ) == zone_id )
		cursor ( plugin::pointer::HAND );

	for ( int32_t k = 0; k < count; k++ ) {

		float x = bar.x + values [ k ] [ 0 ] * bar.w;
		math::rect marker ( x - editor_stop_marker * 0.5f, bar.bottom ( ) + 3.0f, editor_stop_marker, editor_stop_marker );
		bool picked = k == editor_stop;

		c.fill ( math::rect ( x - 0.5f, bar.y, 1.0f, bar.h + 3.0f ), 0.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK ).fade ( 0.45f ) );
		c.outline ( marker, 2.0f, render::color ( values [ k ] [ 1 ] / 255.0f, values [ k ] [ 2 ] / 255.0f, values [ k ] [ 3 ] / 255.0f, 1.0f ), picked ? 2.0f : 1.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );

	}

	if ( zone_state.hover > 0.5f && hovered < 0 )
		tip ( zone_id, L"Click a stop to edit it, drag it to move it, double-click the bar to add one", bar );

	y += zone.h + 6.0f;

	if ( editor_stop < 0 || editor_stop >= count ) {

		c.text ( L"Pick a stop to change its colour", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
		y += row_h + 4.0f;

		return changed;

	}

	int32_t stop = items [ editor_stop ];
	double position = static_cast < double > ( values [ editor_stop ] [ 0 ] );
	double edited = position;
	base::writer label;

	label.add ( L"Stop " ).number ( editor_stop + 1 ).add ( L" of " ).number ( count );
	c.text ( label.text ( ), render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	math::rect number_area ( left + 84.0f, y + 2.0f, base::min ( 80.0f, right - left - 120.0f ), row_h - 4.0f );

	if ( !linked && editor_number ( make_id ( "editor_stop_position", static_cast < int64_t > ( tree.items [ static_cast < size_t > ( stop ) ].id ) ), number_area, edited, 0.005 ) && edited != position ) {

		assets::tree_set_number ( tree, assets::tree_child ( tree, stop, L"m_flPosition" ), base::clamp ( edited, 0.0, 1.0 ) );
		changed = true;

	}

	if ( !linked && count > 2 && icon_button ( make_id ( "editor_stop_remove", gradient_id ), math::vec2 ( right - 11.0f, y + row_h * 0.5f ), 22.0f, icons::REMOVE, 10.0f, L"Remove this stop" ) ) {

		assets::tree_remove ( tree, stop );
		editor_stop = -1;

		return true;

	}

	y += row_h + 4.0f;

	double rgb [ 3 ] = { values [ editor_stop ] [ 1 ], values [ editor_stop ] [ 2 ], values [ editor_stop ] [ 3 ] };

	if ( !linked && draw_editor_picker ( tree.items [ static_cast < size_t > ( stop ) ].id, left, right, y, rgb ) ) {

		gradient_store_color ( tree, stop, rgb );
		changed = true;

	}

	return changed;

}