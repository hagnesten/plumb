#include "plugins/particles/views/color/color.h"
#include "ui/style/icons/icons.h"
#include "base/colors/colors.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

uint32_t particles::editor_pack_rgb ( const double* rgb ) {

	uint32_t packed = 0;

	for ( int32_t k = 0; k < 3; k++ ) {

		double part = base::clamp ( rgb [ k ], 0.0, 255.0 );

		packed = ( packed << 8 ) | static_cast < uint32_t > ( part + 0.5 );

	}

	return packed;

}

bool particles::editor_parse_hex ( const wchar_t* text, uint32_t& out ) {

	if ( !text )
		return false;

	while ( *text == L' ' || *text == L'#' )
		text++;

	uint32_t value = 0;
	int32_t digits = 0;

	for ( ; *text && *text != L' '; text++ ) {

		wchar_t letter = *text;
		uint32_t part = 0;

		if ( letter >= L'0' && letter <= L'9' )
			part = static_cast < uint32_t > ( letter - L'0' );
		else if ( letter >= L'a' && letter <= L'f' )
			part = static_cast < uint32_t > ( letter - L'a' + 10 );
		else if ( letter >= L'A' && letter <= L'F' )
			part = static_cast < uint32_t > ( letter - L'A' + 10 );
		else
			return false;

		value = ( value << 4 ) | part;
		digits++;

	}

	if ( digits == 3 ) {

		uint32_t r = ( value >> 8 ) & 15;
		uint32_t g = ( value >> 4 ) & 15;
		uint32_t b = value & 15;

		value = ( r * 17 ) << 16 | ( g * 17 ) << 8 | b * 17;

	} else if ( digits != 6 )
		return false;

	out = value;

	return true;

}

void particles::editor_hex_text ( uint32_t packed, base::writer& out ) {

	const wchar_t* digits = L"0123456789ABCDEF";

	out.add ( L'#' );

	for ( int32_t shift = 20; shift >= 0; shift -= 4 )
		out.add ( digits [ ( packed >> shift ) & 15 ] );

}

void particles::editor::draw_editor_swatch ( math::rect area, const double* rgb ) {

	uint32_t packed = editor_pack_rgb ( rgb );

	paint ( ).outline ( area, 3.0f, render::rgb ( packed ), 1.0f, ink ( tone::LINE_STRONG ) );

}

bool particles::editor::draw_editor_picker ( uint32_t owner_id, float left, float right, float& y, double* rgb ) {

	plugin::painter& c = paint ( );
	uint32_t packed = editor_pack_rgb ( rgb );
	float hue = 0.0f;
	float saturation = 0.0f;
	float value = 0.0f;
	bool changed = false;

	base::rgb_to_hsv ( packed, hue, saturation, value );

	if ( editor_hue_owner != owner_id ) {

		editor_hue_owner = owner_id;
		editor_hue = hue;

	} else if ( saturation > 0.02f && value > 0.02f && math::abs ( hue - editor_hue ) > 0.02f && active_id ( ) != make_id ( "editor_picker_square", owner_id ) )
		editor_hue = hue;

	math::rect square ( left, y, right - left - editor_hue_width - 6.0f, editor_picker_height );
	math::rect bar ( square.right ( ) + 6.0f, y, editor_hue_width, editor_picker_height );
	float cell_w = square.w / static_cast < float > ( editor_picker_columns );
	float cell_h = square.h / static_cast < float > ( editor_picker_rows );

	for ( int32_t i = 0; i < editor_picker_columns; i++ ) {

		for ( int32_t j = 0; j < editor_picker_rows; j++ ) {

			float s = ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( editor_picker_columns );
			float v = 1.0f - ( static_cast < float > ( j ) + 0.5f ) / static_cast < float > ( editor_picker_rows );

			c.fill ( math::rect ( square.x + static_cast < float > ( i ) * cell_w, square.y + static_cast < float > ( j ) * cell_h, cell_w + 0.6f, cell_h + 0.6f ), 0.0f, render::rgb ( base::hsv_to_rgb ( editor_hue, s, v ) ) );

		}

	}

	float slice = bar.h / static_cast < float > ( editor_hue_slices );

	for ( int32_t i = 0; i < editor_hue_slices; i++ )
		c.fill ( math::rect ( bar.x, bar.y + static_cast < float > ( i ) * slice, bar.w, slice + 0.6f ), 0.0f, render::rgb ( base::hsv_to_rgb ( ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( editor_hue_slices ), 1.0f, 1.0f ) ) );

	c.outline ( square, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE_STRONG ) );
	c.outline ( bar, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE_STRONG ) );

	uint64_t square_id = make_id ( "editor_picker_square", owner_id );
	uint64_t bar_id = make_id ( "editor_picker_hue", owner_id );
	widget& square_state = state ( square_id );
	widget& bar_state = state ( bar_id );

	interact ( square_id, square, square_state );
	interact ( bar_id, bar, bar_state );

	if ( active_id ( ) == square_id && mouse_down ) {

		saturation = base::clamp ( ( mouse.x - square.x ) / square.w, 0.0f, 1.0f );
		value = base::clamp ( 1.0f - ( mouse.y - square.y ) / square.h, 0.0f, 1.0f );
		changed = true;

	}

	if ( active_id ( ) == bar_id && mouse_down ) {

		editor_hue = base::clamp ( ( mouse.y - bar.y ) / bar.h, 0.0f, 0.999f );
		changed = true;

	}

	if ( square_state.hover > 0.5f || bar_state.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

	math::vec2 spot ( square.x + saturation * square.w, square.y + ( 1.0f - value ) * square.h );

	c.ring ( spot, 5.0f, 2.0f, 0.0f, 6.2832f, render::color ( 1.0f, 1.0f, 1.0f, 1.0f ) );
	c.ring ( spot, 6.5f, 1.0f, 0.0f, 6.2832f, render::color ( 0.0f, 0.0f, 0.0f, 0.6f ) );
	c.fill ( math::rect ( bar.x - 2.0f, bar.y + editor_hue * bar.h - 1.5f, bar.w + 4.0f, 3.0f ), 1.0f, ink ( tone::INK ) );
	y += editor_picker_height + 6.0f;

	if ( changed ) {

		packed = base::hsv_to_rgb ( editor_hue, saturation, value );
		rgb [ 0 ] = static_cast < double > ( ( packed >> 16 ) & 255 );
		rgb [ 1 ] = static_cast < double > ( ( packed >> 8 ) & 255 );
		rgb [ 2 ] = static_cast < double > ( packed & 255 );

	}

	base::writer hex;

	editor_hex_text ( packed, hex );

	if ( editor_hex_owner != owner_id || !focused ( editor_hex_field ) ) {

		editor_hex_owner = owner_id;

		if ( !base::same_text ( editor_hex_field.text, hex.text ( ) ) )
			set_field_text ( editor_hex_field, hex.text ( ) );

	}

	c.text ( L"Hex", render::font::SMALL, math::vec2 ( left, y + metric::field * 0.5f ), ink ( tone::INK_SOFT ) );

	math::rect hex_area ( left + 32.0f, y, base::min ( 96.0f, right - left - 32.0f ), metric::field );

	if ( text_field ( make_id ( "editor_picker_hex", owner_id ), editor_hex_field, hex_area, L"#RRGGBB", 0, render::font::MONO ) ) {

		uint32_t typed = 0;

		if ( editor_parse_hex ( editor_hex_field.text, typed ) && typed != packed ) {

			rgb [ 0 ] = static_cast < double > ( ( typed >> 16 ) & 255 );
			rgb [ 1 ] = static_cast < double > ( ( typed >> 8 ) & 255 );
			rgb [ 2 ] = static_cast < double > ( typed & 255 );
			editor_hue_owner = 0;
			changed = true;

		}

	}

	base::writer summary;

	summary.add ( L"H " ).number ( static_cast < int64_t > ( editor_hue * 360.0f + 0.5f ) ).add ( L"\x00B0  S " ).number ( static_cast < int64_t > ( saturation * 100.0f + 0.5f ) ).add ( L"%  V " ).number ( static_cast < int64_t > ( value * 100.0f + 0.5f ) ).add ( L"%" );
	c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( hex_area.right ( ) + 10.0f, y + metric::field * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - hex_area.right ( ) - 10.0f );
	y += metric::field + 8.0f;

	return changed;

}