#include "plugins/vpk/views/source/source.h"
#include "plugins/vpk/views/browser/browser.h"
#include "plugins/vpk/tools/source/source.h"
#include "ui/style/icons/icons.h"
#include "base/utility/utility.h"

void vpk::browser::draw_source_view ( math::rect body ) {

	plugin::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	float row_h = metric::list_row;
	int32_t total = assets_source_lines.count ( );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	base::writer label;

	label.add ( assets::source_kind_name ( assets_source_kind ) ).add ( L", " ).number ( total ).add ( total == 1 ? L" line" : L" lines" );

	if ( assets_source_kind == assets::source_kind::LAYOUT && assets_is_resource )
		label.add ( L", rebuilt from the compiled layout" );

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	c.text ( label.text ( ), render::font::SMALL, math::vec2 ( bar.x + 12.0f, cy ), ink ( tone::INK_SOFT ), render::align::LEFT, right - bar.x - 24.0f - assets_tool_button * 0.5f );

	if ( icon_button ( make_id ( "source_export" ), math::vec2 ( right, cy ), assets_tool_button, icons::EXPORT, 12.0f, base::writer ( ).add ( L"Export as " ).add ( assets_source_kind == assets::source_kind::TEXT ? L"text" : assets::source_kind_extension ( assets_source_kind ) ).add ( L" to the export folder" ).text ( ) ) )
		assets_export_source ( );

	right -= assets_tool_button;

	if ( assets_source_wrap )
		c.fill ( math::rect ( right - assets_tool_button * 0.5f, cy - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "source_wrap" ), math::vec2 ( right, cy ), assets_tool_button, icons::WRAP, 12.0f, assets_source_wrap ? L"Wrapping long lines" : L"Wrap long lines" ) ) {

		assets_source_wrap = !assets_source_wrap;
		assets_source_columns = 0;

	}

	float adv = base::max ( c.measure ( L"0", render::font::MONO ), 1.0f );
	int32_t digits = 1;

	for ( int32_t n = total; n >= 10; n /= 10 )
		digits++;

	float gutter = adv * static_cast < float > ( digits ) + source_gutter_pad * 2.0f;
	int32_t columns = assets_source_wrap ? base::max ( static_cast < int32_t > ( ( view.w - gutter - 24.0f - source_scroll_room ) / adv ), 8 ) : source_line_shown;

	if ( columns != assets_source_columns ) {

		assets_source_columns = columns;
		assets_source_rows.clear ( );

		for ( int32_t line = 0; line < total; line++ ) {

			int32_t from = assets_source_lines [ static_cast < size_t > ( line ) ];
			int32_t to = line + 1 < total ? assets_source_lines [ static_cast < size_t > ( line + 1 ) ] - 1 : assets_source.count ( );
			int32_t start = from;
			int32_t column = 0;
			bool first_row = true;

			for ( int32_t i = from; i < to; i++ ) {

				int32_t width = assets_source [ static_cast < size_t > ( i ) ] == L'\t' ? 4 : 1;

				if ( column + width > columns ) {

					if ( !assets_source_wrap )
						break;

					int32_t cut = i;

					for ( int32_t back = i - 1; back > start + columns / 2; back-- ) {

						if ( assets_source [ static_cast < size_t > ( back ) ] == L' ' ) {

							cut = back + 1;

							break;

						}

					}

					assets_source_rows.push ( start );
					assets_source_rows.push ( cut );
					assets_source_rows.push ( first_row ? line : -1 );
					column = 0;

					for ( int32_t k = cut; k < i; k++ )
						column += assets_source [ static_cast < size_t > ( k ) ] == L'\t' ? 4 : 1;

					start = cut;
					first_row = false;

				}

				column += width;

			}

			int32_t end = assets_source_wrap ? to : base::min ( to, start + columns );

			assets_source_rows.push ( start );
			assets_source_rows.push ( base::max ( end, start ) );
			assets_source_rows.push ( first_row ? line : -1 );

		}

	}

	int32_t rows = assets_source_rows.count ( ) / 3;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	gauge_list ( "assets_source", view, assets_source_scroll, rows, first, shift, doubled );
	c.fill ( math::rect ( view.x, view.y, gutter, view.h ), 0.0f, ink ( tone::PANEL ) );
	c.push_clip ( view );

	for ( int32_t k = 0; k < static_cast < int32_t > ( view.h / row_h ) + 2 && first + k < rows; k++ ) {

		size_t at = static_cast < size_t > ( ( first + k ) * 3 );
		int32_t from = assets_source_rows [ at ];
		int32_t to = assets_source_rows [ at + 1 ];
		int32_t line_index = assets_source_rows [ at + 2 ];
		float y = view.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;
		base::writer line;

		for ( int32_t i = from; i < to; i++ ) {

			wchar_t ch = assets_source [ static_cast < size_t > ( i ) ];

			if ( ch == L'\t' )
				line.add ( L"    " );
			else if ( ch >= 32 )
				line.add ( ch );

		}

		if ( line_index >= 0 )
			c.text ( base::writer ( ).number ( line_index + 1 ).text ( ), render::font::MONO, math::vec2 ( view.x + gutter - source_gutter_pad, y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

		c.text ( line.text ( ), render::font::MONO, math::vec2 ( view.x + gutter + 10.0f, y ), ink ( tone::INK ), render::align::LEFT, view.w - gutter - 24.0f );

	}

	c.pop_clip ( );

}