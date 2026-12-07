#include "plugins/vpk/views/texture/texture.h"
#include "plugins/vpk/views/browser/browser.h"
#include "plugins/vpk/tools/texture/texture.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"

const wchar_t* const vpk::texture_face_names [ 6 ] = { L"+X", L"-X", L"+Y", L"-Y", L"+Z", L"-Z" };

void vpk::browser::draw_texture_view ( math::rect body ) {

	plugin::painter& c = paint ( );
	float chip_h = metric::field - 4.0f;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect foot ( body.x, body.bottom ( ) - metric::list_row - 6.0f, body.w, metric::list_row + 6.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, foot.y - bar.bottom ( ) );
	float x = bar.x + 10.0f;
	float cy = bar.center ( ).y;
	bool changed = false;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( foot, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( foot.x, foot.y, foot.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( assets_tex_vtex && assets_vtex.info.mips > 1 ) {

		x += assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_mip_up" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_LEFT, 10.0f, L"Larger mip level" ) && assets_tex_mip > 0 ) {

			assets_tex_mip--;
			changed = true;

		}

		x += assets_tool_button * 0.5f + 4.0f;

		base::writer label;

		label.add ( L"Mip " ).number ( assets_tex_mip ).add ( L"  " ).number ( assets::vtex_level_width ( assets_vtex, assets_tex_mip ) ).add ( L" \x00D7 " ).number ( assets::vtex_level_height ( assets_vtex, assets_tex_mip ) );
		x += c.text ( label.text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_mip_down" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_RIGHT, 10.0f, L"Smaller mip level" ) && assets_tex_mip + 1 < assets_vtex.info.mips ) {

			assets_tex_mip++;
			changed = true;

		}

		x += assets_tool_button * 0.5f + 10.0f;

	}

	int32_t surfaces = assets_tex_vtex ? assets::vtex_level_depth ( assets_vtex, assets_tex_mip ) * assets_vtex.faces : 1;

	if ( surfaces > 1 ) {

		x += assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_surface_back" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_LEFT, 10.0f, assets_vtex.faces > 1 ? L"Previous face" : L"Previous slice" ) && assets_tex_surface > 0 ) {

			assets_tex_surface--;
			changed = true;

		}

		x += assets_tool_button * 0.5f + 4.0f;

		base::writer label;

		if ( assets_vtex.faces == 6 && surfaces == 6 )
			label.add ( L"Face " ).add ( texture_face_names [ assets_tex_surface % 6 ] );
		else
			label.add ( assets_vtex.flags & assets::vtex_flag_volume ? L"Depth " : L"Slice " ).number ( assets_tex_surface + 1 ).add ( L" of " ).number ( surfaces );

		x += c.text ( label.text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_surface_next" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_RIGHT, 10.0f, assets_vtex.faces > 1 ? L"Next face" : L"Next slice" ) && assets_tex_surface + 1 < surfaces ) {

			assets_tex_surface++;
			changed = true;

		}

		x += assets_tool_button * 0.5f + 10.0f;

	}

	if ( changed && assets_tex_vtex ) {

		assets_tex_surface = base::min ( assets_tex_surface, base::max ( assets::vtex_level_depth ( assets_vtex, assets_tex_mip ) * assets_vtex.faces - 1, 0 ) );
		assets_decode_texture ( );

	}

	const wchar_t* channel_labels [ 4 ] = { L"R", L"G", L"B", L"A" };
	const uint32_t channel_bits [ 4 ] = { assets::channel_red, assets::channel_green, assets::channel_blue, assets::channel_alpha };

	for ( int32_t i = 0; i < 4; i++ ) {

		float w = chip_width ( channel_labels [ i ] );

		if ( gauge_chip ( make_id ( "texture_channel", i ), math::rect ( x, bar.y + 6.0f, w, chip_h ), channel_labels [ i ], ( assets_tex_channels & channel_bits [ i ] ) != 0, true ) ) {

			if ( key_shift )
				assets_tex_channels = channel_bits [ i ];
			else
				assets_tex_channels ^= channel_bits [ i ];

			if ( !assets_tex_channels )
				assets_tex_channels = channel_bits [ i ];

			assets_texture_display ( );

		}

		x += w + 2.0f;

	}

	x += 8.0f;

	if ( assets_tex_image.hdr ) {

		x += assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_darker" ), math::vec2 ( x, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Lower exposure" ) ) {

			assets_tex_exposure -= 0.5f;
			assets_texture_display ( );

		}

		x += assets_tool_button * 0.5f + 4.0f;
		x += c.text ( base::writer ( ).add ( L"Exposure " ).add ( assets_tex_exposure >= 0.0f ? L"+" : L"" ).fixed ( assets_tex_exposure, 1 ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "texture_brighter" ), math::vec2 ( x, cy ), assets_tool_button, icons::ADD, 10.0f, L"Raise exposure" ) ) {

			assets_tex_exposure += 0.5f;
			assets_texture_display ( );

		}

	}

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "texture_export" ), math::vec2 ( right, cy ), assets_tool_button, icons::EXPORT, 12.0f, assets_tex_image.hdr ? L"Export as EXR to the export folder" : L"Export as PNG to the export folder" ) )
		assets_export_texture ( );

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "texture_actual" ), math::vec2 ( right, cy ), assets_tool_button, icons::GRID, 11.0f, L"Actual size (1:1)" ) ) {

		assets_tex_zoom = 1.0f;
		assets_tex_center = math::vec2 ( 0.5f, 0.5f );

	}

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "texture_fit" ), math::vec2 ( right, cy ), assets_tool_button, icons::FULL_SCREEN, 11.0f, L"Fit to view" ) ) {

		assets_tex_zoom = 0.0f;
		assets_tex_center = math::vec2 ( 0.5f, 0.5f );

	}

	c.fill ( view, 0.0f, ink ( tone::SUNKEN ) );

	base::writer info;

	if ( assets_tex_vtex ) {

		info.add ( assets::texture_format_name ( assets_vtex.info.format ) ).add ( L", " ).number ( assets_vtex.info.width ).add ( L" \x00D7 " ).number ( assets_vtex.info.height ).add ( L", " ).number ( assets_vtex.info.mips ).add ( assets_vtex.info.mips == 1 ? L" mip" : L" mips" );

		if ( assets_vtex.flags & assets::vtex_flag_cube )
			info.add ( L", cube map" );

		if ( assets_vtex.depth > 1 )
			info.add ( assets_vtex.flags & assets::vtex_flag_volume ? L", volume " : L", array " ).number ( assets_vtex.depth );

		if ( assets_vtex.ycocg )
			info.add ( L", YCoCg" );

		if ( assets_vtex.hemi_normal )
			info.add ( L", hemi-octahedral normal" );

		if ( assets_vtex.crop_width )
			info.add ( L", used area " ).number ( assets_vtex.crop_width ).add ( L" \x00D7 " ).number ( assets_vtex.crop_height );

	} else if ( assets_tex_image.width )
		info.number ( assets_tex_image.width ).add ( L" \x00D7 " ).number ( assets_tex_image.height );

	if ( !assets_tex_image.width || assets_tex_bgra.empty ( ) ) {

		c.text ( assets_tex_problem.empty ( ) ? L"This texture could not be decoded." : assets_tex_problem.get ( ), render::font::SMALL, math::vec2 ( view.x + 14.0f, view.y + 16.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, view.w - 28.0f );
		c.text ( info.text ( ), render::font::SMALL, math::vec2 ( foot.x + 12.0f, foot.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, foot.w - 24.0f );

		return;

	}

	if ( assets_tex_uploaded != assets_tex_revision || assets_tex_stamp != gpu->picture_stamp ( ) ) {

		gpu->picture_upload ( assets_tex_bgra.data ( ), assets_tex_image.width, assets_tex_image.height );
		assets_tex_uploaded = assets_tex_revision;
		assets_tex_stamp = gpu->picture_stamp ( );

	}

	float image_w = static_cast < float > ( assets_tex_image.width );
	float image_h = static_cast < float > ( assets_tex_image.height );
	float fit = base::min ( base::min ( ( view.w - 24.0f ) / image_w, ( view.h - 24.0f ) / image_h ), texture_fit_limit );
	float scale = assets_tex_zoom > 0.0f ? assets_tex_zoom : base::max ( fit, assets_texture_zoom_min );
	uint64_t pan_id = make_id ( "texture_pan" );
	widget& pan = state ( pan_id );

	interact ( pan_id, view, pan );
	scroll_region ( pan_id, view );

	if ( active_id ( ) == pan_id && mouse_down ) {

		if ( !press_event ) {

			assets_tex_center.x -= ( mouse.x - assets_tex_grab.x ) / ( image_w * scale );
			assets_tex_center.y -= ( mouse.y - assets_tex_grab.y ) / ( image_h * scale );

			if ( assets_tex_zoom <= 0.0f )
				assets_tex_zoom = scale;

		}

		assets_tex_grab = mouse;

	}

	float wheel = take_wheel ( pan_id );

	if ( wheel != 0.0f ) {

		float next = base::clamp ( scale * math::exp ( wheel * texture_zoom_log ), assets_texture_zoom_min, assets_texture_zoom_max );

		math::vec2 under ( assets_tex_center.x + ( mouse.x - view.center ( ).x ) / ( image_w * scale ), assets_tex_center.y + ( mouse.y - view.center ( ).y ) / ( image_h * scale ) );

		assets_tex_center = math::vec2 ( under.x - ( mouse.x - view.center ( ).x ) / ( image_w * next ), under.y - ( mouse.y - view.center ( ).y ) / ( image_h * next ) );
		assets_tex_zoom = next;
		scale = next;

	}

	if ( pan.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

	float shown_w = image_w * scale;
	float shown_h = image_h * scale;
	math::rect shown ( math::floor ( view.center ( ).x - assets_tex_center.x * shown_w ), math::floor ( view.center ( ).y - assets_tex_center.y * shown_h ), shown_w, shown_h );
	render::color light = ink ( tone::PANEL );
	render::color dark = ink ( tone::SUNKEN );

	c.push_clip ( view );
	c.picture ( shown, math::rect ( 0.0f, 0.0f, 1.0f, 1.0f ), scale >= texture_sharp_scale, light.r, dark.r * 0.85f );
	c.pop_clip ( );

	base::writer readout;
	int32_t px = static_cast < int32_t > ( math::floor ( ( mouse.x - shown.x ) / scale ) );
	int32_t py = static_cast < int32_t > ( math::floor ( ( mouse.y - shown.y ) / scale ) );

	if ( view.contains ( mouse ) && px >= 0 && py >= 0 && px < assets_tex_image.width && py < assets_tex_image.height ) {

		size_t at = ( static_cast < size_t > ( py ) * assets_tex_image.width + px ) * 4;

		readout.add ( L"x " ).number ( px ).add ( L"  y " ).number ( py ).add ( L"   " );

		if ( assets_tex_image.hdr )
			readout.add ( L"R " ).fixed ( assets_tex_image.rgbaf [ at ], 3 ).add ( L"  G " ).fixed ( assets_tex_image.rgbaf [ at + 1 ], 3 ).add ( L"  B " ).fixed ( assets_tex_image.rgbaf [ at + 2 ], 3 ).add ( L"  A " ).fixed ( assets_tex_image.rgbaf [ at + 3 ], 3 );
		else
			readout.add ( L"R " ).number ( assets_tex_image.rgba [ at ] ).add ( L"  G " ).number ( assets_tex_image.rgba [ at + 1 ] ).add ( L"  B " ).number ( assets_tex_image.rgba [ at + 2 ] ).add ( L"  A " ).number ( assets_tex_image.rgba [ at + 3 ] );

	}

	float readout_w = readout.size ( ) ? c.text ( readout.text ( ), render::font::MONO, math::vec2 ( foot.right ( ) - 12.0f, foot.center ( ).y ), ink ( tone::NUMBER ), render::align::RIGHT ) : 0.0f;

	info.add ( L", " ).number ( static_cast < int32_t > ( scale * 100.0f + 0.5f ) ).add ( L"%" );
	c.text ( info.text ( ), render::font::SMALL, math::vec2 ( foot.x + 12.0f, foot.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, foot.w - 36.0f - readout_w );

}