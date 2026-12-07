#include "plugins/vpk/views/browser/browser.h"
#include "plugins/vpk/tools/panes/panes.h"
#include "ui/style/icons/icons.h"
#include "plugins/vpk/views/model/model.h"
#include "base/strings/strings.h"
#include "base/clock/clock.h"
#include "platform/keys/keys.h"

void vpk::browser::draw_assets_tool ( math::rect area ) {

	plugin::painter& c = paint ( );
	math::rect header ( area.x, area.y, area.w, metric::header );
	base::writer summary;

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::PACKAGE, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );

	float title_w = c.text ( L"VPK Browser", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	if ( assets_archive.entries.empty ( ) )
		summary.add ( L"No archive open" );
	else
		summary.add ( assets::format_name ( assets_archive.format ) ).add ( L", " ).number ( assets_shown.count ( ) ).add ( L" of " ).number ( assets_archive.entries.count ( ) ).add ( L" files shown" );

	float summary_x = area.x + 32.0f + title_w + 14.0f;
	float summary_w = c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( summary_x, header.center ( ).y ), ink ( tone::INK_FAINT ) );
	float right = header.right ( ) - 14.0f;

	if ( !binary_loaded ( ) && assets_alone ) {

		if ( icon_button ( make_id ( "assets_close_tool" ), math::vec2 ( header.right ( ) - 18.0f, header.center ( ).y ), 22.0f, icons::CANCEL, 9.0f, L"Close VPK Browser" ) )
			assets_alone = false;

		right -= 26.0f;

	}

	assets_verify_step ( );

	if ( !assets_note.empty ( ) )
		c.text ( assets_note.get ( ), render::font::SMALL, math::vec2 ( right, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( assets_note.alpha ( base::seconds ( ) ) ), render::align::RIGHT, right - summary_x - summary_w - 40.0f );

	float top = header.bottom ( );

	if ( !assets_tabs.empty ( ) ) {

		math::rect strip ( area.x, top, area.w, metric::header );

		draw_assets_tabs ( strip );
		top = strip.bottom ( );

	}

	draw_assets ( math::rect ( area.x, top, area.w, area.bottom ( ) - top ) );

}

void vpk::browser::assets_sort_head ( math::rect area, const wchar_t* label, assets::sort_key key, bool right_aligned ) {

	plugin::painter& c = paint ( );
	uint64_t id = make_id ( "assets_sort_head", static_cast < int32_t > ( key ) );
	widget& item = state ( id );
	bool sorted = assets_sort.key == key;
	float label_w = c.measure ( label, render::font::SMALL );

	if ( interact ( id, area, item ) )
		assets_sort_by ( key );

	if ( item.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

	tone shade = sorted || item.hover > 0.5f ? tone::INK_SOFT : tone::INK_FAINT;
	float text_x = right_aligned ? area.right ( ) : area.x;

	c.text ( label, render::font::SMALL, math::vec2 ( text_x, area.center ( ).y ), ink ( shade ), right_aligned ? render::align::RIGHT : render::align::LEFT );

	if ( sorted )
		c.icon ( assets_sort.descending ? icons::CHEVRON_DOWN : icons::CHEVRON_UP, math::vec2 ( right_aligned ? area.right ( ) - label_w - 9.0f : area.x + label_w + 9.0f, area.center ( ).y ), 8.0f, ink ( tone::INK_FAINT ) );

}

void vpk::browser::draw_assets ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;

	if ( !assets_toggle_request.empty ( ) ) {

		base::text request = assets_toggle_request;

		assets_toggle_request.set ( L"" );
		assets_toggle_folder ( request.get ( ) );

	}

	math::rect first_bar ( area.x, area.y, area.w, metric::field + 8.0f );
	math::rect second_bar ( area.x, first_bar.bottom ( ), area.w, metric::field + 8.0f );
	math::rect third_bar ( area.x, second_bar.bottom ( ), area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = first_bar.y + 4.0f;
	const wchar_t* open_label = L"Open";
	float w = chip_width ( open_label );
	float field_w = base::max ( area.w - w - 34.0f - assets_tool_button - 4.0f, 160.0f );

	c.fill ( first_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( second_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( third_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( third_bar.x, third_bar.bottom ( ) - 1.0f, third_bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	bool submitted = text_field ( make_id ( "assets_path" ), assets_path, math::rect ( x, y, field_w, metric::field ), L"Archive: a .vpk, .pak, .utoc, Unity bundle or assets file", 0, render::font::MONO );

	x += field_w + 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "assets_browse" ), math::vec2 ( x, first_bar.center ( ).y ), assets_tool_button, icons::FOLDER_OPEN, 13.0f, L"Browse for an archive" ) )
		run ( command_open );

	x += assets_tool_button * 0.5f + 6.0f;

	if ( gauge_chip ( make_id ( "assets_open" ), math::rect ( x, y + 2.0f, w, chip_h ), open_label, false, assets_path.length > 0 ) || submitted )
		assets_open ( assets_path.text );

	x = area.x + 10.0f;
	y = second_bar.y + 4.0f;
	text_field ( make_id ( "assets_filter" ), assets_filter, math::rect ( x, y, 200.0f, metric::field ), L"Filter by name", icons::FILTER, render::font::UI );

	if ( assets_filter.revision != assets_filter_revision )
		assets_refilter ( );

	x += 206.0f;

	const wchar_t* kinds [ 9 ] = { L"All", L"Textures", L"Meshes", L"Materials", L"Particles", L"Animations", L"Sounds", L"Text", L"Data" };
	int32_t kind_values [ 9 ] = { -1, 2, 3, 5, 6, 7, 4, 1, 8 };

	for ( int32_t i = 0; i < 9; i++ ) {

		w = chip_width ( kinds [ i ] );

		if ( x + w > area.right ( ) - 10.0f )
			break;

		if ( gauge_chip ( make_id ( "assets_kind", i ), math::rect ( x, y + 2.0f, w, chip_h ), kinds [ i ], assets_kind == kind_values [ i ], true ) ) {

			assets_kind = kind_values [ i ];
			assets_refilter ( );

		}

		x += w + 2.0f;

	}

	x = area.x + 10.0f;
	y = third_bar.y + 4.0f;

	float folder_w = base::min ( 320.0f, base::max ( area.w - 330.0f, 140.0f ) );

	text_field ( make_id ( "assets_folder" ), assets_folder, math::rect ( x, y, folder_w, metric::field ), L"Export into this folder", 0, render::font::MONO );

	x += folder_w + 6.0f;

	const wchar_t* one_label = L"Export file";
	const wchar_t* all_label = L"Export all";

	w = chip_width ( one_label );

	if ( gauge_chip ( make_id ( "assets_one" ), math::rect ( x, y + 2.0f, w, chip_h ), one_label, false, assets_pick >= 0 && assets_folder.length > 0 ) )
		assets_export ( false );

	x += w + 2.0f;
	w = chip_width ( all_label );

	if ( gauge_chip ( make_id ( "assets_all" ), math::rect ( x, y + 2.0f, w, chip_h ), all_label, false, !assets_archive.entries.empty ( ) && assets_folder.length > 0 ) )
		assets_export ( true );

	x += w + 10.0f + assets_tool_button * 0.5f;

	bool verifying = assets_verify_at >= 0 || assets_verify_chunk >= 0;

	if ( verifying )
		c.fill ( math::rect ( x - assets_tool_button * 0.5f, third_bar.center ( ).y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "assets_verify" ), math::vec2 ( x, third_bar.center ( ).y ), assets_tool_button, icons::CHECK, 12.0f, verifying ? L"Stop checking" : L"Verify CRC and MD5 checksums" ) && !assets_archive.entries.empty ( ) ) {

		if ( verifying ) {

			assets_verify_at = -1;
			assets_verify_chunk = -1;
			assets_note.set ( L"Checking stopped." );

		} else
			assets_verify_start ( );

	}

	math::rect body ( area.x, third_bar.bottom ( ), area.w, area.bottom ( ) - third_bar.bottom ( ) );

	assets_layout_setup ( );

	if ( !assets_dock.loaded ) {

		assets_dock.panes [ assets_preview_pane ].size = body.w - math::floor ( body.w * assets_list_share );
		assets_dock.loaded = true;

	}

	layout::arrange ( assets_dock, body );
	layout::handles ( assets_dock, *this );

	math::rect main = assets_dock.center;
	float list_w = main.w;
	math::rect heads ( main.x, main.y, list_w, row_h + 4.0f );
	math::rect list ( main.x, heads.bottom ( ), list_w, main.h - heads.h );
	math::rect preview = layout::area ( assets_dock, assets_preview_pane );
	float gap = adv * 2.0f;
	float w_kind = adv * 8.0f;
	float w_size = adv * 9.0f;
	float w_path = list.w - 24.0f - w_kind - w_size - gap * 2.0f;
	float x_path = list.x + 12.0f;
	float x_kind = x_path + w_path + gap;
	float x_size = x_kind + w_kind + gap;

	c.fill ( heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	assets_sort_head ( math::rect ( x_path, heads.y, w_path, heads.h ), L"File", assets::sort_key::NAME, false );
	assets_sort_head ( math::rect ( x_kind, heads.y, w_kind, heads.h ), L"Type", assets::sort_key::TYPE, false );
	assets_sort_head ( math::rect ( x_size, heads.y, w_size, heads.h ), L"Size", assets::sort_key::SIZE, true );

	int32_t total = assets_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "assets_rows", list, assets_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		const asset_row& row = assets_rows [ static_cast < size_t > ( picked ) ];

		if ( row.entry < 0 )
			assets_toggle_request.set ( row.folder.get ( ) );
		else if ( doubled && assets::is_archive_path ( assets_archive.entries [ static_cast < size_t > ( row.entry ) ].path.get ( ) ) )
			assets_open_nested ( row.entry );
		else if ( doubled && ( assets_kind >= 0 || assets_filter.length > 0 ) ) {

			int32_t target = row.entry;

			set_field_text ( assets_filter, L"" );
			assets_filter_revision = assets_filter.revision;
			assets_kind = -1;
			assets_reveal ( target );

			if ( target != assets_previewed )
				assets_select ( target );

		} else if ( row.entry != assets_previewed )
			assets_select ( row.entry );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const asset_row& row = assets_rows [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		float indent = assets_tree_indent * static_cast < float > ( row.depth );
		math::rect line ( list.x, ry, list.w, row_h );

		if ( row.entry >= 0 && row.entry == assets_pick )
			c.fill ( line, 0.0f, ink ( tone::SELECT ) );
		else if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		for ( int32_t d = 0; d < row.depth; d++ )
			c.fill ( math::rect ( math::floor ( x_path + assets_tree_indent * static_cast < float > ( d ) + 6.0f ), ry, 1.0f, row_h ), 0.0f, ink ( tone::LINE ) );

		float chevron_x = x_path + indent + 6.0f;
		float icon_x = chevron_x + 16.0f;
		float name_x = icon_x + 13.0f;

		if ( row.entry < 0 ) {

			c.icon ( row.open ? icons::CHEVRON_DOWN : icons::CHEVRON_RIGHT, math::vec2 ( chevron_x, cy ), 9.0f, ink ( tone::INK_FAINT ) );
			c.icon ( row.open ? icons::FOLDER_OPEN : icons::FOLDER, math::vec2 ( icon_x, cy ), 14.0f, ink ( tone::ACCENT ) );
			c.text ( row.label.get ( ), render::font::UI, math::vec2 ( name_x, cy ), ink ( tone::INK ), render::align::LEFT, x_path + w_path - name_x );

			continue;

		}

		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( row.entry ) ];
		uint32_t glyph = icons::DOCUMENT;
		tone glyph_tone = tone::INK_FAINT;

		if ( entry.kind == assets::asset_kind::TEXTURE ) {

			glyph = icons::PICTURE;
			glyph_tone = tone::STRING;

		} else if ( entry.kind == assets::asset_kind::MESH ) {

			glyph = icons::LAYERS;
			glyph_tone = tone::FUNCTION;

		} else if ( entry.kind == assets::asset_kind::SOUND ) {

			glyph = icons::VOLUME;
			glyph_tone = tone::NUMBER;

		} else if ( entry.kind == assets::asset_kind::TEXT ) {

			glyph = icons::FORM;
			glyph_tone = tone::INK_SOFT;

		} else if ( entry.kind == assets::asset_kind::MATERIAL ) {

			glyph = icons::THEME;
			glyph_tone = tone::KEYWORD;

		} else if ( entry.kind == assets::asset_kind::PARTICLE ) {

			glyph = icons::BOLT;
			glyph_tone = tone::WARNING;

		} else if ( entry.kind == assets::asset_kind::ANIMATION ) {

			glyph = icons::PLAY;
			glyph_tone = tone::TYPE;

		} else if ( entry.kind == assets::asset_kind::DATA ) {

			glyph = icons::TILES;
			glyph_tone = tone::INK_SOFT;

		}

		bool missing = assets::entry_missing ( assets_archive, entry );
		uint8_t status = row.entry < assets_status.count ( ) ? assets_status [ static_cast < size_t > ( row.entry ) ] : 0;
		tone name_tone = missing ? tone::INK_FAINT : ( status == 2 ? tone::DANGER : tone::INK );

		c.icon ( glyph, math::vec2 ( icon_x, cy ), 13.0f, ink ( missing ? tone::INK_FAINT : glyph_tone ) );
		c.text ( row.label.get ( ), render::font::UI, math::vec2 ( name_x, cy ), ink ( name_tone ), render::align::LEFT, x_path + w_path - name_x );

		if ( missing )
			c.text ( L"part missing", render::font::SMALL, math::vec2 ( x_kind, cy ), ink ( tone::WARNING ) );
		else if ( status == 2 )
			c.text ( L"bad CRC", render::font::SMALL, math::vec2 ( x_kind, cy ), ink ( tone::DANGER ) );
		else
			c.text ( assets::kind_name ( entry.kind ), render::font::SMALL, math::vec2 ( x_kind, cy ), ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).bytes ( entry.size ).text ( ), render::font::SMALL, math::vec2 ( x_size + w_size, cy ), ink ( tone::INK_SOFT ), render::align::RIGHT );

	}

	if ( !total )
		c.text ( assets_archive.entries.empty ( ) ? L"Type the path of an archive and press Open." : L"Nothing matches the filter.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, list.w - 28.0f );

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "assets_bar" ), list, assets_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );
	draw_assets_preview ( math::rect ( preview.x + 1.0f, preview.y, preview.w - 1.0f, preview.h ) );
	layout::overlay ( assets_dock, *this );
	assets_layout_save ( );

}

void vpk::browser::draw_assets_preview ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect head ( area.x, area.y, area.w, row_h * 2.0f + 8.0f );
	math::rect body ( area.x, head.bottom ( ), area.w, area.bottom ( ) - head.bottom ( ) );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( head, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( head.x, head.bottom ( ) - 1.0f, head.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) ) {

		c.text ( L"Pick a file to preview it.", render::font::SMALL, math::vec2 ( head.x + 12.0f, head.center ( ).y ), ink ( tone::INK_FAINT ) );

		return;

	}

	const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ];
	base::writer detail;

	detail.add ( assets::kind_name ( entry.kind ) ).add ( L", " ).grouped ( static_cast < uint64_t > ( assets_bytes.count ( ) ) ).add ( L" bytes" );

	if ( assets_tex_image.width )
		detail.add ( L", " ).number ( assets_tex_image.width ).add ( L" x " ).number ( assets_tex_image.height );

	if ( assets_has_sound )
		detail.add ( L", " ).number ( assets_sound.channels ).add ( assets_sound.channels == 1 ? L" channel, " : L" channels, " ).number ( assets_sound.rate ).add ( L" Hz, " ).fixed ( static_cast < double > ( assets_sound.frames ) / assets_sound.rate, 2 ).add ( L" s" );

	if ( !assets_lines.empty ( ) || assets_has_model )
		detail.add ( L", " ).number ( assets_vertices ).add ( L" vertices, " ).number ( assets_faces ).add ( L" faces" );

	if ( assets_has_model && !assets_skins.empty ( ) )
		detail.add ( L", " ).number ( assets_skins.count ( ) ).add ( L" skins" );

	c.text ( entry.path.get ( ), render::font::MONO, math::vec2 ( head.x + 12.0f, head.y + row_h * 0.5f + 4.0f ), ink ( tone::FUNCTION ), render::align::LEFT, head.w - 24.0f );
	c.text ( detail.text ( ), render::font::SMALL, math::vec2 ( head.x + 12.0f, head.y + row_h * 1.5f + 4.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, head.w - 24.0f );

	if ( assets_bytes.empty ( ) ) {

		c.text ( L"This file could not be unpacked.", render::font::SMALL, math::vec2 ( body.x + 14.0f, body.y + 14.0f ), ink ( tone::INK_FAINT ) );

		return;

	}

	if ( assets_is_resource ) {

		bool viewer = assets_has_model || assets_has_particles || assets_is_texture || assets_is_material || assets_is_vsnd || assets_has_source || assets_has_sound || !assets_lines.empty ( );
		math::rect strip ( body.x, body.y, body.w, metric::field + 8.0f );
		const uint32_t glyphs [ 5 ] = { icons::PICTURE, icons::LIST, icons::CODE, icons::LINK, icons::CHIP };
		const wchar_t* tips [ 5 ] = { L"Preview", L"Blocks", L"Data", L"References", L"Hex" };

		if ( assets_inspect == 0 && !viewer && assets_problem.empty ( ) )
			assets_inspect = assets_kv3_ready ? 2 : 1;

		c.fill ( strip, 0.0f, ink ( tone::PANEL ) );
		c.fill ( math::rect ( strip.x, strip.bottom ( ) - 1.0f, strip.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

		float sx = strip.x + 10.0f + assets_tool_button * 0.5f;

		for ( int32_t i = 0; i < 5; i++ ) {

			if ( i == 0 && !viewer && assets_problem.empty ( ) )
				continue;

			math::vec2 at ( sx, strip.center ( ).y );

			if ( assets_inspect == i )
				c.fill ( math::rect ( at.x - assets_tool_button * 0.5f, at.y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

			if ( icon_button ( make_id ( "assets_inspect", i ), at, assets_tool_button, glyphs [ i ], 12.0f, tips [ i ] ) ) {

				assets_inspect = i;
				assets_inspect_scroll = scroller ( );

			}

			sx += assets_tool_button + 2.0f;

		}

		body = math::rect ( body.x, strip.bottom ( ), body.w, body.bottom ( ) - strip.bottom ( ) );

		if ( assets_inspect != 0 ) {

			draw_assets_inspector ( body, viewer );

			return;

		}

	}

	if ( !assets_problem.empty ( ) ) {

		c.text ( assets_problem.get ( ), render::font::SMALL, math::vec2 ( body.x + 14.0f, body.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, body.w - 28.0f );

		return;

	}

	if ( assets_has_model ) {

		draw_assets_model ( body );

		return;

	}

	if ( assets_is_texture ) {

		draw_texture_view ( body );

		return;

	}

	if ( assets_is_material ) {

		draw_material_view ( body );

		return;

	}

	if ( assets_is_vsnd ) {

		draw_sound_view ( body );

		return;

	}

	if ( assets_has_particles ) {

		draw_particle_view ( body );

		return;

	}

	if ( assets_has_source ) {

		draw_source_view ( body );

		return;

	}

	if ( assets_has_sound ) {

		float middle = body.y + 70.0f;
		float step = base::max ( 2.0f, math::floor ( ( body.w - 24.0f ) / static_cast < float > ( assets::preview_peaks ) ) );

		for ( int32_t i = 0; i < assets::preview_peaks; i++ ) {

			float height = 2.0f + static_cast < float > ( assets_sound.peaks [ i ] ) / 32768.0f * 56.0f;

			c.fill ( math::rect ( body.x + 12.0f + step * static_cast < float > ( i ), middle - height, step - 1.0f, height * 2.0f ), 0.0f, ink ( tone::ACCENT ) );

		}

		return;

	}

	if ( !assets_lines.empty ( ) ) {

		uint64_t orbit_id = make_id ( "assets_orbit" );
		widget& orbit = state ( orbit_id );

		interact ( orbit_id, body, orbit );

		if ( active_id ( ) == orbit_id && mouse_down ) {

			if ( !press_event ) {

				assets_yaw += ( mouse.x - assets_grab.x ) * 0.01f;
				assets_pitch = base::clamp ( assets_pitch + ( mouse.y - assets_grab.y ) * 0.01f, -1.5f, 1.5f );

			}

			assets_grab = mouse;

		}

		if ( orbit.hover > 0.5f )
			cursor ( plugin::pointer::HAND );

		float cx = body.x + body.w * 0.5f;
		float cy = body.y + body.h * 0.5f;
		float scale = base::min ( body.w, body.h ) * 0.42f * assets_zoom;
		float sin_yaw = math::sin ( assets_yaw );
		float cos_yaw = math::cos ( assets_yaw );
		float sin_pitch = math::sin ( assets_pitch );
		float cos_pitch = math::cos ( assets_pitch );

		for ( const assets::line_segment& segment : assets_lines ) {

			float ax = segment.ax * cos_yaw - segment.az * sin_yaw;
			float az = segment.ax * sin_yaw + segment.az * cos_yaw;
			float ay = segment.ay * cos_pitch - az * sin_pitch;
			float bx = segment.bx * cos_yaw - segment.bz * sin_yaw;
			float bz = segment.bx * sin_yaw + segment.bz * cos_yaw;
			float by = segment.by * cos_pitch - bz * sin_pitch;
			float dx = ( bx - ax ) * scale;
			float dy = ( by - ay ) * scale;
			int32_t steps = base::min ( assets_line_samples, static_cast < int32_t > ( ( math::abs ( dx ) + math::abs ( dy ) ) / 1.5f ) + 1 );

			for ( int32_t s = 0; s <= steps; s++ ) {

				float t = static_cast < float > ( s ) / static_cast < float > ( steps );

				c.fill ( math::rect ( cx + ( ax + ( bx - ax ) * t ) * scale, cy - ( ay + ( by - ay ) * t ) * scale, 1.5f, 1.5f ), 0.0f, ink ( tone::INK_SOFT ) );

			}

		}

		c.text ( L"Drag to turn the model", render::font::SMALL, math::vec2 ( body.right ( ) - 12.0f, body.bottom ( ) - 16.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

		return;

	}

	int32_t limit = base::min ( assets_bytes.count ( ), assets_text_limit );

	if ( entry.kind == assets::asset_kind::TEXT ) {

		base::list < int32_t > starts;

		starts.push ( 0 );

		for ( int32_t i = 0; i < limit; i++ ) {

			if ( assets_bytes [ static_cast < size_t > ( i ) ] == '\n' )
				starts.push ( i + 1 );

		}

		int32_t total = starts.count ( );
		int32_t first = 0;
		float shift = 0.0f;
		bool doubled = false;

		gauge_list ( "assets_text", body, assets_text_scroll, total, first, shift, doubled );
		c.push_clip ( body );

		for ( int32_t k = 0; k < static_cast < int32_t > ( body.h / row_h ) + 2 && first + k < total; k++ ) {

			int32_t from = starts [ static_cast < size_t > ( first + k ) ];
			int32_t to = first + k + 1 < total ? starts [ static_cast < size_t > ( first + k + 1 ) ] - 1 : limit;
			base::writer line;

			for ( int32_t i = from; i < to && i < from + 300; i++ ) {

				uint8_t b = assets_bytes [ static_cast < size_t > ( i ) ];

				line.add ( b == '\t' ? L' ' : ( b >= 32 && b < 127 ? static_cast < wchar_t > ( b ) : L'.' ) );

			}

			c.text ( line.text ( ), render::font::MONO, math::vec2 ( body.x + 12.0f, body.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, body.w - 24.0f );

		}

		c.pop_clip ( );

		return;

	}

	int32_t rows = base::min ( ( limit + assets_hex_row - 1 ) / assets_hex_row, static_cast < int32_t > ( body.h / row_h ) );

	for ( int32_t r = 0; r < rows; r++ ) {

		base::writer hex;
		base::writer ascii;
		float cy = body.y + static_cast < float > ( r ) * row_h + row_h * 0.5f + 4.0f;

		for ( int32_t i = 0; i < assets_hex_row && r * assets_hex_row + i < limit; i++ ) {

			uint8_t b = assets_bytes [ static_cast < size_t > ( r * assets_hex_row + i ) ];

			hex.hex ( b, 2 ).add ( L" " );
			ascii.add ( b >= 32 && b < 127 ? static_cast < wchar_t > ( b ) : L'.' );

		}

		c.text ( base::writer ( ).hex ( static_cast < uint64_t > ( r * assets_hex_row ), 4 ).text ( ), render::font::MONO, math::vec2 ( body.x + 12.0f, cy ), ink ( tone::ADDRESS ) );
		c.text ( hex.text ( ), render::font::MONO, math::vec2 ( body.x + 12.0f + adv * 6.0f, cy ), ink ( tone::INK ) );
		c.text ( ascii.text ( ), render::font::MONO, math::vec2 ( body.x + 12.0f + adv * 6.0f + adv * 3.0f * static_cast < float > ( assets_hex_row ) + adv, cy ), ink ( tone::INK_SOFT ) );

	}

}

void vpk::browser::draw_assets_model ( math::rect body ) {

	plugin::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float y = bar.y + 4.0f;
	float x = bar.x + 10.0f;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( !assets_skins.empty ( ) ) {

		float field_w = base::min ( 180.0f, base::max ( body.w * 0.22f, 110.0f ) );

		text_field ( make_id ( "assets_skin_find" ), assets_skin_field, math::rect ( x, y, field_w, metric::field ), L"Find a skin", icons::FILTER, render::font::UI );

		if ( assets_skin_field.revision != assets_skin_field_revision ) {

			assets_skin_field_revision = assets_skin_field.revision;

			for ( int32_t i = 0; assets_skin_field.length && i < assets_skins.count ( ); i++ ) {

				const wchar_t* searched = i < assets_skin_names.count ( ) ? assets_skin_names [ static_cast < size_t > ( i ) ].get ( ) : L"";

				if ( base::contains_folded ( searched, assets_skin_field.text ) || base::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( i ) ] ) ].path.get ( ), assets_skin_field.text ) ) {

					if ( i != assets_skin )
						assets_pick_skin ( i );

					break;

				}

			}

		}

		x += field_w + 6.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "assets_skin_previous" ), math::vec2 ( x, bar.center ( ).y ), assets_tool_button, icons::CHEVRON_LEFT, 10.0f, L"Previous skin" ) )
			assets_pick_skin ( assets_skin < 0 ? assets_skins.count ( ) - 1 : assets_skin - 1 );

		x += assets_tool_button;

		if ( icon_button ( make_id ( "assets_skin_next" ), math::vec2 ( x, bar.center ( ).y ), assets_tool_button, icons::CHEVRON_RIGHT, 10.0f, L"Next skin" ) )
			assets_pick_skin ( assets_skin + 1 >= assets_skins.count ( ) ? -1 : assets_skin + 1 );

		x += assets_tool_button * 0.5f + 8.0f;

	}

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "assets_fullscreen" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, assets_fullscreen ? icons::BACK_TO_WINDOW : icons::FULL_SCREEN, 12.0f, assets_fullscreen ? L"Exit fullscreen (Esc)" : L"Fullscreen" ) ) {

		assets_fullscreen = !assets_fullscreen;
		ask ( assets_fullscreen ? plugin::request::FULLSCREEN : plugin::request::WINDOWED );

	}

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "assets_reset_view" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, icons::REFRESH, 12.0f, L"Reset view" ) )
		assets_frame_model ( );

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "assets_gltf" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, icons::EXPORT, 12.0f, L"Export as glTF (.glb) with textures, skeleton and animations" ) )
		assets_export_gltf ( );

	right -= assets_tool_button;

	services::model_editing* model_editor = static_cast < services::model_editing* > ( owner->service ( services::model_editor_name ) );

	if ( model_editor ) {

		if ( icon_button ( make_id ( "assets_model_edit" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, icons::PENCIL, 12.0f, L"Edit in the Model Editor" ) )
			model_editor->open_model_entry ( assets_pick );

		right -= assets_tool_button;

	}

	if ( assets_fly )
		c.fill ( math::rect ( right - assets_tool_button * 0.5f, bar.center ( ).y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "assets_fly" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, icons::FLY, 12.0f, assets_fly ? L"Back to orbiting" : L"Free camera: WASD to fly, Q and E down and up" ) ) {

		assets_fly = !assets_fly;
		assets_fly_clock = 0.0;

	}

	right -= assets_tool_button;

	if ( assets_model_panel )
		c.fill ( math::rect ( right - assets_tool_button * 0.5f, bar.center ( ).y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "assets_model_options" ), math::vec2 ( right, bar.center ( ).y ), assets_tool_button, icons::LAYERS, 12.0f, assets_model_panel ? L"Hide model options" : L"Model options: LOD, body groups, skins, skeleton" ) )
		assets_model_panel = !assets_model_panel;

	right -= assets_tool_button * 0.5f + 10.0f;

	base::writer skin_name;
	render::color skin_tone = ink ( tone::INK_SOFT );

	if ( assets_skin < 0 )
		skin_name.add ( assets_skins.empty ( ) ? L"Model material" : L"Default finish" );
	else {

		skin_name.add ( assets_skin < assets_skin_names.count ( ) ? assets_skin_names [ static_cast < size_t > ( assets_skin ) ].get ( ) : L"" );

		int32_t rank = assets_skin < assets_skin_rarity.count ( ) ? assets::rarity_rank ( assets_skin_rarity [ static_cast < size_t > ( assets_skin ) ].get ( ) ) : 0;

		skin_tone = rank > 0 ? render::rgb ( assets::rarity_colors [ rank ] ) : ink ( tone::FUNCTION );

	}

	float name_w = right - x > 40.0f ? c.text ( skin_name.text ( ), render::font::UI, math::vec2 ( x, bar.center ( ).y ), skin_tone, render::align::LEFT, right - x - 70.0f ) : 0.0f;

	if ( assets_skin >= 0 && right - x > 120.0f )
		c.text ( base::writer ( ).number ( assets_skin + 1 ).add ( L" of " ).number ( assets_skins.count ( ) ).text ( ), render::font::SMALL, math::vec2 ( x + name_w + 10.0f, bar.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( assets_model_panel && view.w > model_panel_width * 1.6f ) {

		math::rect panel ( view.right ( ) - model_panel_width, view.y, model_panel_width, view.h );

		draw_model_panel ( panel );
		view.w -= model_panel_width;

	}

	uint64_t orbit_id = make_id ( "assets_model_orbit" );
	widget& orbit = state ( orbit_id );

	interact ( orbit_id, view, orbit );
	scroll_region ( orbit_id, view );

	if ( active_id ( ) == orbit_id && mouse_down ) {

		if ( !press_event ) {

			float eye [ 3 ] = { };

			render::orbit_eye ( assets_camera, eye );
			assets_camera.yaw += ( mouse.x - assets_grab.x ) * model_drag_speed;
			assets_camera.pitch = base::clamp ( assets_camera.pitch + ( mouse.y - assets_grab.y ) * model_drag_speed, -1.5f, 1.5f );

			if ( assets_fly )
				render::orbit_keep_eye ( assets_camera, eye );

			redraw ( 2 );

		}

		assets_grab = mouse;

	}

	float wheel = take_wheel ( orbit_id );

	if ( assets_fly ) {

		if ( wheel != 0.0f )
			assets_fly_speed = base::clamp ( assets_fly_speed * math::exp ( wheel * 0.2231436f ), 0.05f, 50.0f );

		wheel = 0.0f;

		float forward = ( keys_held [ 'W' ] ? 1.0f : 0.0f ) - ( keys_held [ 'S' ] ? 1.0f : 0.0f );
		float across = ( keys_held [ 'D' ] ? 1.0f : 0.0f ) - ( keys_held [ 'A' ] ? 1.0f : 0.0f );
		float rise = ( keys_held [ 'E' ] ? 1.0f : 0.0f ) - ( keys_held [ 'Q' ] ? 1.0f : 0.0f );
		bool moving = !owner->editing ( ) && ( forward != 0.0f || across != 0.0f || rise != 0.0f );

		if ( moving ) {

			double step = assets_fly_clock > 0.0 ? base::min ( clock - assets_fly_clock, 0.1 ) : 0.0;
			float size = 0.0f;

			for ( int32_t i = 0; i < 3; i++ )
				size += ( assets_model.high [ i ] - assets_model.low [ i ] ) * ( assets_model.high [ i ] - assets_model.low [ i ] );

			float speed = base::max ( math::sqrt ( size ), 1.0f ) * 0.6f * assets_fly_speed * ( key_shift || keys_held [ keys::SHIFT ] ? model_fly_fast : 1.0f ) * static_cast < float > ( step );

			render::orbit_fly ( assets_camera, forward * speed, across * speed, rise * speed );
			assets_fly_clock = clock;
			redraw ( 2 );

		} else
			assets_fly_clock = 0.0;

	}

	if ( wheel != 0.0f && view.w > 8.0f && view.h > 8.0f ) {

		float before = assets_camera.distance;
		float after = base::clamp ( before * math::exp ( -wheel * model_zoom_step ), 0.5f, 100000.0f );
		float sine = 0.0f;
		float cosine = 1.0f;
		float yaw_sine = 0.0f;
		float yaw_cosine = 1.0f;
		float pitch_sine = 0.0f;
		float pitch_cosine = 1.0f;

		math::sin_cos ( assets_camera.field * 0.5f, sine, cosine );
		math::sin_cos ( assets_camera.yaw, yaw_sine, yaw_cosine );
		math::sin_cos ( assets_camera.pitch, pitch_sine, pitch_cosine );

		float half_h = before * ( cosine > 0.0f ? sine / cosine : 1.0f );
		float half_w = half_h * view.w / view.h;
		float across = ( ( mouse.x - view.center ( ).x ) / ( view.w * 0.5f ) ) * half_w;
		float down = ( ( mouse.y - view.center ( ).y ) / ( view.h * 0.5f ) ) * half_h;
		float right [ 3 ] = { -yaw_cosine, 0.0f, yaw_sine };
		float up [ 3 ] = { -pitch_sine * yaw_sine, pitch_cosine, -pitch_sine * yaw_cosine };
		float pull = 1.0f - after / before;

		for ( int32_t i = 0; i < 3; i++ )
			assets_camera.center [ i ] += ( right [ i ] * across - up [ i ] * down ) * pull;

		assets_camera.distance = after;
		redraw ( 2 );

	}

	if ( orbit.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	float aspect = view.w / view.h;

	if ( math::abs ( assets_view_aspect - aspect ) > 0.001f && assets_frame_pending ) {

		assets_view_aspect = aspect;
		assets_frame_model ( );

	}

	assets_view_aspect = aspect;
	assets_frame_pending = false;
	float near_plane = base::max ( assets_camera.distance * 0.01f, 0.05f );
	float far_plane = assets_camera.distance * 20.0f + 100.0f;

	render::orbit_matrix ( assets_camera, aspect, near_plane, far_plane, scene_matrix, scene_eye );

	float to_eye [ 3 ] = { scene_eye [ 0 ] - assets_camera.center [ 0 ], scene_eye [ 1 ] - assets_camera.center [ 1 ], scene_eye [ 2 ] - assets_camera.center [ 2 ] };

	scene_light [ 0 ] = to_eye [ 0 ] + to_eye [ 2 ] * 0.6f;
	scene_light [ 1 ] = assets_camera.distance * 0.9f;
	scene_light [ 2 ] = to_eye [ 2 ] - to_eye [ 0 ] * 0.6f;
	scene_width = base::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	scene_height = base::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );
	scene_wanted = true;

	if ( gpu ) {

		float middle [ 3 ] = { };
		float reach = 0.0f;

		for ( int32_t i = 0; i < 3; i++ ) {

			middle [ i ] = ( assets_model.high [ i ] + assets_model.low [ i ] ) * 0.5f;
			reach += ( assets_model.high [ i ] - assets_model.low [ i ] ) * ( assets_model.high [ i ] - assets_model.low [ i ] ) * 0.25f;

		}

		gpu->scene_mode ( assets_render_mode );
		gpu->scene_shadow_bounds ( middle, math::sqrt ( reach ) * 1.05f, assets_shadows );

	}

	c.scene ( view, 0.0f, 1.0f );

	if ( orbit.hover > 0.01f ) {

		c.push_alpha ( orbit.hover );
		c.text ( assets_fly ? L"Drag to look, WASD to fly, Q and E down and up, Shift for speed, scroll to change speed" : L"Drag to turn, scroll to zoom", render::font::SMALL, math::vec2 ( view.right ( ) - 12.0f, view.bottom ( ) - 14.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT, view.w - 24.0f );
		c.pop ( );

	}

}