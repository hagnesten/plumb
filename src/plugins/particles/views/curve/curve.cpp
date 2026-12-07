#include "plugins/particles/views/curve/curve.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

int32_t particles::curve_read ( const assets::kv3_tree& tree, int32_t spline, float ( *keys ) [ 4 ], int32_t* items, int32_t room ) {

	int32_t count = 0;

	if ( spline < 0 || spline >= tree.items.count ( ) )
		return 0;

	for ( int32_t child : tree.items [ static_cast < size_t > ( spline ) ].children ) {

		if ( count >= room )
			break;

		if ( !tree.items [ static_cast < size_t > ( child ) ].alive || tree.items [ static_cast < size_t > ( child ) ].kind != assets::kv3_kind::OBJECT )
			continue;

		keys [ count ] [ 0 ] = static_cast < float > ( assets::tree_number ( tree, child, L"x", 0.0 ) );
		keys [ count ] [ 1 ] = static_cast < float > ( assets::tree_number ( tree, child, L"y", 0.0 ) );
		keys [ count ] [ 2 ] = static_cast < float > ( assets::tree_number ( tree, child, L"m_flSlopeIncoming", 0.0 ) );
		keys [ count ] [ 3 ] = static_cast < float > ( assets::tree_number ( tree, child, L"m_flSlopeOutgoing", 0.0 ) );
		items [ count ] = child;
		count++;

	}

	return count;

}

void particles::curve_store ( assets::kv3_tree& tree, const float ( *keys ) [ 4 ], const int32_t* items, int32_t count ) {

	const wchar_t* names [ 4 ] = { L"x", L"y", L"m_flSlopeIncoming", L"m_flSlopeOutgoing" };

	for ( int32_t k = 0; k < count; k++ )
		for ( int32_t part = 0; part < 4; part++ )
			assets::tree_set_number ( tree, assets::tree_child ( tree, items [ k ], names [ part ] ), static_cast < double > ( keys [ k ] [ part ] ) );

}

void particles::curve_smooth ( const assets::kv3_tree& tree, int32_t tangents, float ( *keys ) [ 4 ], int32_t count ) {

	base::list < int32_t > modes;

	if ( tangents >= 0 )
		for ( int32_t child : tree.items [ static_cast < size_t > ( tangents ) ].children )
			if ( tree.items [ static_cast < size_t > ( child ) ].alive )
				modes.push ( child );

	auto slope = [ & ] ( int32_t a, int32_t b ) {

		float dx = keys [ b ] [ 0 ] - keys [ a ] [ 0 ];

		return math::abs ( dx ) > 1e-6f ? ( keys [ b ] [ 1 ] - keys [ a ] [ 1 ] ) / dx : 0.0f;

	};

	for ( int32_t k = 0; k < count && count > 1; k++ ) {

		int32_t before = k > 0 ? k - 1 : k;
		int32_t after = k + 1 < count ? k + 1 : k;
		float spline = slope ( before, after );

		for ( int32_t side = 0; side < 2; side++ ) {

			const wchar_t* mode = k < modes.count ( ) ? assets::tree_string ( tree, modes [ static_cast < size_t > ( k ) ], side == 0 ? L"m_nIncomingTangent" : L"m_nOutgoingTangent" ) : L"CURVE_TANGENT_SPLINE";
			float& target = keys [ k ] [ side + 2 ];

			if ( base::contains_folded ( mode, L"SPLINE" ) )
				target = spline;
			else if ( base::contains_folded ( mode, L"LINEAR" ) )
				target = side == 0 ? slope ( before, k == 0 ? after : k ) : slope ( k == count - 1 ? before : k, after );
			else if ( base::contains_folded ( mode, L"FLAT" ) )
				target = 0.0f;

		}

	}

}

void particles::curve_set_pair ( assets::kv3_tree& tree, int32_t owner, const wchar_t* key, float a, float b ) {

	int32_t pair = assets::tree_child ( tree, owner, key );

	if ( pair < 0 )
		pair = assets::tree_add ( tree, owner, -1, assets::kv3_kind::ARRAY, key );

	while ( tree.items [ static_cast < size_t > ( pair ) ].children.count ( ) < 2 )
		assets::tree_add ( tree, pair, -1, assets::kv3_kind::REAL, nullptr );

	assets::tree_set_number ( tree, tree.items [ static_cast < size_t > ( pair ) ].children [ 0 ], static_cast < double > ( a ) );
	assets::tree_set_number ( tree, tree.items [ static_cast < size_t > ( pair ) ].children [ 1 ], static_cast < double > ( b ) );

}

void particles::curve_rebuild ( assets::kv3_tree& tree, int32_t curve, const float ( *keys ) [ 4 ], int32_t count, const wchar_t* mode ) {

	const wchar_t* names [ 4 ] = { L"x", L"y", L"m_flSlopeIncoming", L"m_flSlopeOutgoing" };
	int32_t spline = assets::tree_child ( tree, curve, L"m_spline" );
	int32_t tangents = assets::tree_child ( tree, curve, L"m_tangents" );

	if ( spline < 0 )
		spline = assets::tree_add ( tree, curve, -1, assets::kv3_kind::ARRAY, L"m_spline" );

	if ( tangents < 0 )
		tangents = assets::tree_add ( tree, curve, -1, assets::kv3_kind::ARRAY, L"m_tangents" );

	base::list < int32_t > old_keys = tree.items [ static_cast < size_t > ( spline ) ].children;
	base::list < int32_t > old_modes = tree.items [ static_cast < size_t > ( tangents ) ].children;

	for ( int32_t item : old_keys )
		assets::tree_remove ( tree, item );

	for ( int32_t item : old_modes )
		assets::tree_remove ( tree, item );

	float low [ 2 ] = { };
	float high [ 2 ] = { };

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t key = assets::tree_add ( tree, spline, -1, assets::kv3_kind::OBJECT, nullptr );
		int32_t tangent = assets::tree_add ( tree, tangents, -1, assets::kv3_kind::OBJECT, nullptr );

		for ( int32_t part = 0; part < 4; part++ )
			assets::tree_set_number ( tree, assets::tree_add ( tree, key, -1, assets::kv3_kind::REAL, names [ part ] ), static_cast < double > ( keys [ k ] [ part ] ) );

		assets::tree_set_string ( tree, assets::tree_add ( tree, tangent, -1, assets::kv3_kind::STRING, L"m_nIncomingTangent" ), mode );
		assets::tree_set_string ( tree, assets::tree_add ( tree, tangent, -1, assets::kv3_kind::STRING, L"m_nOutgoingTangent" ), mode );

		for ( int32_t axis = 0; axis < 2; axis++ ) {

			low [ axis ] = k == 0 ? keys [ k ] [ axis ] : base::min ( low [ axis ], keys [ k ] [ axis ] );
			high [ axis ] = k == 0 ? keys [ k ] [ axis ] : base::max ( high [ axis ], keys [ k ] [ axis ] );

		}

	}

	curve_set_pair ( tree, curve, L"m_vDomainMins", low [ 0 ], low [ 1 ] );
	curve_set_pair ( tree, curve, L"m_vDomainMaxs", high [ 0 ], high [ 1 ] );

}

bool particles::editor::draw_editor_curve ( assets::kv3_tree& tree, int32_t curve, float left, float right, float& y ) {

	plugin::painter& c = paint ( );
	uint32_t curve_id = tree.items [ static_cast < size_t > ( curve ) ].id;
	bool linked = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	int32_t spline = assets::tree_child ( tree, curve, L"m_spline" );
	int32_t tangents = assets::tree_child ( tree, curve, L"m_tangents" );
	float keys [ editor_curve_room ] [ 4 ] = { };
	int32_t items [ editor_curve_room ] = { };
	int32_t count = curve_read ( tree, spline, keys, items, editor_curve_room );
	bool changed = false;

	if ( editor_curve_owner != curve_id ) {

		editor_curve_owner = curve_id;
		editor_curve_key = -1;

	}

	int32_t mins = assets::tree_child ( tree, curve, L"m_vDomainMins" );
	int32_t maxs = assets::tree_child ( tree, curve, L"m_vDomainMaxs" );
	float x_low = 0.0f;
	float x_high = 1.0f;
	float y_low = 0.0f;
	float y_high = 1.0f;

	if ( mins >= 0 && maxs >= 0 && tree.items [ static_cast < size_t > ( mins ) ].children.count ( ) >= 2 && tree.items [ static_cast < size_t > ( maxs ) ].children.count ( ) >= 2 ) {

		auto part = [ & ] ( int32_t pair, int32_t index ) {

			const assets::kv3_item& value = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( pair ) ].children [ static_cast < size_t > ( index ) ] ) ];

			return static_cast < float > ( value.kind == assets::kv3_kind::INTEGER ? static_cast < double > ( value.integer ) : value.real );

		};

		float dx0 = part ( mins, 0 );
		float dy0 = part ( mins, 1 );
		float dx1 = part ( maxs, 0 );
		float dy1 = part ( maxs, 1 );

		if ( dx1 - dx0 > 1e-5f ) {

			x_low = dx0;
			x_high = dx1;

		}

		if ( dy1 - dy0 > 1e-5f ) {

			y_low = dy0;
			y_high = dy1;

		}

	}

	for ( int32_t k = 0; k < count; k++ ) {

		x_low = base::min ( x_low, keys [ k ] [ 0 ] );
		x_high = base::max ( x_high, keys [ k ] [ 0 ] );
		y_low = base::min ( y_low, keys [ k ] [ 1 ] );
		y_high = base::max ( y_high, keys [ k ] [ 1 ] );

	}

	float preset_low = y_low;
	float preset_high = y_high;
	float pad = ( y_high - y_low ) * 0.1f;

	y_low -= pad;
	y_high += pad;

	math::rect box ( left, y, right - left, editor_curve_height );
	math::rect inner ( box.x + 8.0f, box.y + 8.0f, box.w - 16.0f, box.h - 16.0f );

	auto to_screen = [ & ] ( float x, float value ) {

		return math::vec2 ( inner.x + ( x - x_low ) / ( x_high - x_low ) * inner.w, inner.bottom ( ) - ( value - y_low ) / ( y_high - y_low ) * inner.h );

	};

	c.fill ( box, metric::radius, ink ( tone::SUNKEN ) );

	for ( int32_t q = 0; q <= 4; q++ ) {

		float t = static_cast < float > ( q ) * 0.25f;

		c.fill ( math::rect ( inner.x + inner.w * t, inner.y, 1.0f, inner.h ), 0.0f, ink ( tone::LINE ).fade ( q == 0 || q == 4 ? 1.0f : 0.5f ) );
		c.fill ( math::rect ( inner.x, inner.y + inner.h * t, inner.w, 1.0f ), 0.0f, ink ( tone::LINE ).fade ( q == 0 || q == 4 ? 1.0f : 0.5f ) );

	}

	if ( count > 0 ) {

		float previous = 0.0f;

		float start = static_cast < float > ( static_cast < int32_t > ( inner.x ) );

		for ( float px = 0.0f; start + px <= inner.right ( ); px += 1.0f ) {

			float x = x_low + base::clamp ( ( start + px - inner.x ) / inner.w, 0.0f, 1.0f ) * ( x_high - x_low );
			float sy = to_screen ( x, assets::particle_curve ( keys, count, x ) ).y;

			if ( px > 0.0f ) {

				float top = static_cast < float > ( static_cast < int32_t > ( base::min ( previous, sy ) - 0.5f ) );
				float bottom = base::max ( previous, sy ) + 1.0f;

				c.fill ( math::rect ( start + px - 1.0f, top, 2.0f, base::max ( bottom - top, 2.0f ) ), 0.0f, ink ( tone::ACCENT ) );

			}

			previous = sy;

		}

	} else
		c.text ( L"No keys. Double-click to add one or pick a shape below", render::font::SMALL, box.center ( ), ink ( tone::INK_FAINT ), render::align::CENTER, box.w - 16.0f );

	uint64_t box_id = make_id ( "editor_curve_box", curve_id );
	widget& box_state = state ( box_id );
	int32_t hovered = -1;
	float nearest = editor_curve_pick;

	interact ( box_id, box, box_state );

	for ( int32_t k = 0; k < count && over ( box ); k++ ) {

		math::vec2 at = to_screen ( keys [ k ] [ 0 ], keys [ k ] [ 1 ] );
		float distance = math::abs ( at.x - mouse.x ) + math::abs ( at.y - mouse.y );

		if ( distance < nearest ) {

			nearest = distance;
			hovered = k;

		}

	}

	auto mouse_value = [ & ] ( float& x, float& value ) {

		x = x_low + base::clamp ( ( mouse.x - inner.x ) / inner.w, 0.0f, 1.0f ) * ( x_high - x_low );
		value = y_low + base::clamp ( ( inner.bottom ( ) - mouse.y ) / inner.h, -0.5f, 1.5f ) * ( y_high - y_low );

	};

	if ( !linked && active_id ( ) == box_id && press_event ) {

		if ( hovered >= 0 ) {

			editor_curve_key = hovered;

		} else if ( editor_click_id == box_id && clock - editor_click_time < 0.35 && count < editor_curve_room ) {

			float x = 0.0f;
			float value = 0.0f;
			int32_t at = 0;

			mouse_value ( x, value );

			while ( at < count && keys [ at ] [ 0 ] < x )
				at++;

			for ( int32_t k = count; k > at; k-- )
				for ( int32_t part = 0; part < 4; part++ )
					keys [ k ] [ part ] = keys [ k - 1 ] [ part ];

			keys [ at ] [ 0 ] = x;
			keys [ at ] [ 1 ] = value;
			count++;
			curve_smooth ( tree, -1, keys, count );
			curve_rebuild ( tree, curve, keys, count, L"CURVE_TANGENT_SPLINE" );
			editor_curve_key = at;
			editor_click_id = 0;
			changed = true;

		} else {

			editor_curve_key = -1;
			editor_click_id = box_id;
			editor_click_time = clock;

		}

	}

	if ( !linked && !changed && active_id ( ) == box_id && mouse_down && !press_event && editor_curve_key >= 0 && editor_curve_key < count ) {

		int32_t k = editor_curve_key;
		float x = 0.0f;
		float value = 0.0f;

		mouse_value ( x, value );

		if ( k > 0 )
			x = base::max ( x, keys [ k - 1 ] [ 0 ] + ( x_high - x_low ) * 0.001f );

		if ( k + 1 < count )
			x = base::min ( x, keys [ k + 1 ] [ 0 ] - ( x_high - x_low ) * 0.001f );

		if ( x != keys [ k ] [ 0 ] || value != keys [ k ] [ 1 ] ) {

			keys [ k ] [ 0 ] = x;
			keys [ k ] [ 1 ] = value;
			curve_smooth ( tree, tangents, keys, count );
			curve_store ( tree, keys, items, count );
			changed = true;

		}

	}

	if ( hovered >= 0 || ( active_id ( ) == box_id && editor_curve_key >= 0 ) )
		cursor ( plugin::pointer::HAND );

	for ( int32_t k = 0; k < count; k++ ) {

		math::vec2 at = to_screen ( keys [ k ] [ 0 ], keys [ k ] [ 1 ] );
		bool picked = k == editor_curve_key;

		c.circle ( at, picked || k == hovered ? 5.0f : 4.0f, ink ( tone::PANEL ) );
		c.circle ( at, picked ? 3.5f : 2.5f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK ) );

	}

	if ( hovered >= 0 || ( editor_curve_key >= 0 && editor_curve_key < count && active_id ( ) == box_id ) ) {

		int32_t shown = hovered >= 0 ? hovered : editor_curve_key;
		base::writer where;

		where.fixed ( keys [ shown ] [ 0 ], 3 ).add ( L", " ).fixed ( keys [ shown ] [ 1 ], 3 );
		c.text ( where.text ( ), render::font::MONO, math::vec2 ( box.right ( ) - 8.0f, box.y + 12.0f ), ink ( tone::INK_SOFT ), render::align::RIGHT );

	} else if ( box_state.hover > 0.5f && count > 0 )
		c.text ( L"Drag keys, double-click to add", render::font::SMALL, math::vec2 ( box.right ( ) - 8.0f, box.y + 12.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	y += box.h + 6.0f;

	const wchar_t* labels [ 5 ] = { L"Linear", L"Ease", L"In", L"Out", L"Pulse" };
	const wchar_t* tips [ 5 ] = { L"Straight line from low to high", L"Smooth start and end", L"Starts slow, ends fast", L"Starts fast, ends slow", L"Rises to the top in the middle and falls back" };
	float chip_h = metric::field - 4.0f;
	float x = left;
	float lo_x = x_low;
	float hi_x = x_high;
	float rise = ( preset_high - preset_low ) / ( hi_x - lo_x );

	for ( int32_t p = 0; p < 5; p++ ) {

		float w = chip_width ( labels [ p ] );
		math::rect chip ( x, y, w, chip_h );
		uint64_t chip_id = make_id ( "editor_curve_preset", static_cast < int64_t > ( curve_id ) * 8 + p );

		if ( x + w > right - 30.0f )
			break;

		if ( gauge_chip ( chip_id, chip, labels [ p ], false, !linked ) && !linked ) {

			float shape [ 3 ] [ 4 ] = { };
			int32_t made = 2;

			shape [ 0 ] [ 0 ] = lo_x;
			shape [ 0 ] [ 1 ] = preset_low;
			shape [ 1 ] [ 0 ] = hi_x;
			shape [ 1 ] [ 1 ] = preset_high;

			if ( p == 0 ) {

				shape [ 0 ] [ 2 ] = shape [ 0 ] [ 3 ] = shape [ 1 ] [ 2 ] = shape [ 1 ] [ 3 ] = rise;

			} else if ( p == 2 ) {

				shape [ 1 ] [ 2 ] = shape [ 1 ] [ 3 ] = rise * 2.0f;

			} else if ( p == 3 ) {

				shape [ 0 ] [ 2 ] = shape [ 0 ] [ 3 ] = rise * 2.0f;

			} else if ( p == 4 ) {

				shape [ 1 ] [ 0 ] = ( lo_x + hi_x ) * 0.5f;
				shape [ 2 ] [ 0 ] = hi_x;
				shape [ 2 ] [ 1 ] = preset_low;
				made = 3;

			}

			curve_rebuild ( tree, curve, shape, made, L"CURVE_TANGENT_FREE" );
			editor_curve_key = -1;
			changed = true;

		}

		if ( over ( chip ) )
			tip ( chip_id, tips [ p ], chip );

		x += w + 4.0f;

	}

	if ( !linked && editor_curve_key >= 0 && editor_curve_key < count && count > 2 && !changed ) {

		if ( icon_button ( make_id ( "editor_curve_remove", curve_id ), math::vec2 ( right - 11.0f, y + chip_h * 0.5f ), 22.0f, icons::REMOVE, 10.0f, L"Remove the selected key" ) ) {

			for ( int32_t k = editor_curve_key; k + 1 < count; k++ )
				for ( int32_t part = 0; part < 4; part++ )
					keys [ k ] [ part ] = keys [ k + 1 ] [ part ];

			count--;
			curve_smooth ( tree, -1, keys, count );
			curve_rebuild ( tree, curve, keys, count, L"CURVE_TANGENT_SPLINE" );
			editor_curve_key = -1;
			changed = true;

		}

	}

	y += chip_h + 8.0f;

	return changed;

}