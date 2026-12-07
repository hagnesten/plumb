#include "ui/views/assets/assets.h"
#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"

void ui::app::draw_assets ( math::rect area ) {

	render::canvas& c = canvas;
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
	float w = wire_chip_width ( c, open_label );
	float field_w = base::max ( area.w - w - 34.0f, 160.0f );

	c.fill ( first_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( second_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( third_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( third_bar.x, third_bar.bottom ( ) - 1.0f, third_bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	bool submitted = text_field ( make_id ( "assets_path" ), assets_path, math::rect ( x, y, field_w, metric::field ), L"Archive: a .vpk, .pak, .utoc, Unity bundle or assets file", 0, render::font::MONO );

	x += field_w + 6.0f;

	if ( gauge_chip ( make_id ( "assets_open" ), math::rect ( x, y + 2.0f, w, chip_h ), open_label, false, assets_path.length > 0 ) || submitted )
		assets_open ( assets_path.text );

	x = area.x + 10.0f;
	y = second_bar.y + 4.0f;
	text_field ( make_id ( "assets_filter" ), assets_filter, math::rect ( x, y, 200.0f, metric::field ), L"Filter by name", icons::FILTER, render::font::UI );

	if ( assets_filter.revision != assets_filter_revision )
		assets_refilter ( );

	x += 206.0f;

	const wchar_t* kinds [ 5 ] = { L"All", L"Textures", L"Meshes", L"Sounds", L"Text" };
	int32_t kind_values [ 5 ] = { -1, 2, 3, 4, 1 };

	for ( int32_t i = 0; i < 5; i++ ) {

		w = wire_chip_width ( c, kinds [ i ] );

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

	w = wire_chip_width ( c, one_label );

	if ( gauge_chip ( make_id ( "assets_one" ), math::rect ( x, y + 2.0f, w, chip_h ), one_label, false, assets_pick >= 0 && assets_folder.length > 0 ) )
		assets_export ( false );

	x += w + 2.0f;
	w = wire_chip_width ( c, all_label );

	if ( gauge_chip ( make_id ( "assets_all" ), math::rect ( x, y + 2.0f, w, chip_h ), all_label, false, !assets_archive.entries.empty ( ) && assets_folder.length > 0 ) )
		assets_export ( true );

	math::rect body ( area.x, third_bar.bottom ( ), area.w, area.bottom ( ) - third_bar.bottom ( ) );
	float list_w = math::floor ( body.w * assets_list_share );
	math::rect heads ( body.x, body.y, list_w, row_h + 4.0f );
	math::rect list ( body.x, heads.bottom ( ), list_w, body.h - heads.h );
	math::rect preview ( body.x + list_w, body.y, body.w - list_w, body.h );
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
	c.text ( L"File", render::font::SMALL, math::vec2 ( x_path, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Type", render::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Size", render::font::SMALL, math::vec2 ( x_size, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = assets_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "assets_rows", list, assets_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		const asset_row& row = assets_rows [ static_cast < size_t > ( picked ) ];

		if ( row.entry < 0 )
			assets_toggle_request.set ( row.folder.get ( ) );
		else if ( row.entry != assets_previewed )
			assets_select ( row.entry );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const asset_row& row = assets_rows [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		float indent = adv * 2.0f * static_cast < float > ( row.depth );

		if ( row.entry >= 0 && row.entry == assets_pick )
			c.fill ( math::rect ( list.x, ry, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		if ( row.entry < 0 ) {

			c.text ( row.open ? L"-" : L"+", render::font::MONO, math::vec2 ( x_path + indent, cy ), ink ( tone::INK_SOFT ) );
			c.text ( row.label.get ( ), render::font::MONO, math::vec2 ( x_path + indent + adv * 2.0f, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_path - indent - adv * 2.0f );

			continue;

		}

		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( row.entry ) ];

		c.text ( row.label.get ( ), render::font::MONO, math::vec2 ( x_path + indent + adv * 2.0f, cy ), ink ( tone::INK ), render::align::LEFT, w_path - indent - adv * 2.0f );
		c.text ( assets::kind_name ( entry.kind ), render::font::MONO, math::vec2 ( x_kind, cy ), entry.kind == assets::asset_kind::OTHER ? ink ( tone::INK_FAINT ) : ink ( tone::FUNCTION ) );
		c.text ( base::writer ( ).grouped ( entry.size ).text ( ), render::font::MONO, math::vec2 ( x_size, cy ), ink ( tone::NUMBER ) );

	}

	if ( !total )
		c.text ( assets_archive.entries.empty ( ) ? L"Type the path of an archive and press Open." : L"Nothing matches the filter.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, list.w - 28.0f );

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "assets_bar" ), list, assets_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );
	c.fill ( math::rect ( preview.x, preview.y, 1.0f, preview.h ), 0.0f, ink ( tone::LINE ) );
	draw_assets_preview ( math::rect ( preview.x + 1.0f, preview.y, preview.w - 1.0f, preview.h ) );

}

void ui::app::draw_assets_preview ( math::rect area ) {

	render::canvas& c = canvas;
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

	if ( assets_image.width )
		detail.add ( L", " ).number ( assets_image.width ).add ( L" x " ).number ( assets_image.height );

	if ( assets_has_sound )
		detail.add ( L", " ).number ( assets_sound.channels ).add ( assets_sound.channels == 1 ? L" channel, " : L" channels, " ).number ( assets_sound.rate ).add ( L" Hz, " ).fixed ( static_cast < double > ( assets_sound.frames ) / assets_sound.rate, 2 ).add ( L" s" );

	if ( !assets_lines.empty ( ) )
		detail.add ( L", " ).number ( assets_vertices ).add ( L" vertices, " ).number ( assets_faces ).add ( L" faces" );

	c.text ( entry.path.get ( ), render::font::MONO, math::vec2 ( head.x + 12.0f, head.y + row_h * 0.5f + 4.0f ), ink ( tone::FUNCTION ), render::align::LEFT, head.w - 24.0f );
	c.text ( detail.text ( ), render::font::SMALL, math::vec2 ( head.x + 12.0f, head.y + row_h * 1.5f + 4.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, head.w - 24.0f );

	if ( assets_bytes.empty ( ) ) {

		c.text ( L"This file could not be unpacked.", render::font::SMALL, math::vec2 ( body.x + 14.0f, body.y + 14.0f ), ink ( tone::INK_FAINT ) );

		return;

	}

	if ( !assets_problem.empty ( ) ) {

		c.text ( assets_problem.get ( ), render::font::SMALL, math::vec2 ( body.x + 14.0f, body.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, body.w - 28.0f );

		return;

	}

	if ( assets_image.width ) {

		float shown = static_cast < float > ( assets_preview_cells * assets_preview_cell );
		int32_t cells_x = base::min ( assets_image.width, assets_preview_cells );
		int32_t cells_y = base::min ( assets_image.height, assets_preview_cells );
		float cell = shown / static_cast < float > ( base::max ( cells_x, cells_y ) );

		c.fill ( math::rect ( body.x + 12.0f, body.y + 12.0f, cell * static_cast < float > ( cells_x ), cell * static_cast < float > ( cells_y ) ), 0.0f, ink ( tone::SUNKEN ) );

		for ( int32_t py = 0; py < cells_y; py++ ) {

			for ( int32_t px = 0; px < cells_x; px++ ) {

				int32_t sx = px * assets_image.width / cells_x;
				int32_t sy = py * assets_image.height / cells_y;
				const uint8_t* p = assets_image.bgra.data ( ) + ( sy * assets_image.width + sx ) * 4;

				if ( p [ 3 ] < 16 )
					continue;

				c.fill ( math::rect ( body.x + 12.0f + cell * static_cast < float > ( px ), body.y + 12.0f + cell * static_cast < float > ( py ), math::ceil ( cell ), math::ceil ( cell ) ), 0.0f, render::color ( p [ 2 ] / 255.0f, p [ 1 ] / 255.0f, p [ 0 ] / 255.0f, 1.0f ) );

			}

		}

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

		if ( active_id == orbit_id && mouse_down ) {

			if ( !press_event ) {

				assets_yaw += ( mouse.x - assets_grab.x ) * 0.01f;
				assets_pitch = base::clamp ( assets_pitch + ( mouse.y - assets_grab.y ) * 0.01f, -1.5f, 1.5f );

			}

			assets_grab = mouse;

		}

		if ( orbit.hover > 0.5f )
			wanted_cursor = pointer::HAND;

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