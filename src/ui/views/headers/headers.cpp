#include "ui/views/headers/headers.h"
#include "ui/views/dosheaders/dosheaders.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "ui/style/format/format.h"
#include "base/strings/strings.h"

void ui::describe_time ( uint32_t stamp, base::writer& out ) {

	int64_t days = static_cast < int64_t > ( stamp ) / 86400;
	int64_t rest = static_cast < int64_t > ( stamp ) % 86400;
	int64_t z = days + 719468;
	int64_t era = z / 146097;
	int64_t doe = z - era * 146097;
	int64_t yoe = ( doe - doe / 1460 + doe / 36524 - doe / 146096 ) / 365;
	int64_t year = yoe + era * 400;
	int64_t doy = doe - ( 365 * yoe + yoe / 4 - yoe / 100 );
	int64_t mp = ( 5 * doy + 2 ) / 153;
	int64_t day = doy - ( 153 * mp + 2 ) / 5 + 1;
	int64_t month = mp < 10 ? mp + 3 : mp - 9;

	if ( month <= 2 )
		year++;

	out.number ( year ).add ( L'-' );

	if ( month < 10 )
		out.add ( L'0' );

	out.number ( month ).add ( L'-' );

	if ( day < 10 )
		out.add ( L'0' );

	out.number ( day ).add ( L' ' );

	if ( rest / 3600 < 10 )
		out.add ( L'0' );

	out.number ( rest / 3600 ).add ( L':' );

	if ( rest / 60 % 60 < 10 )
		out.add ( L'0' );

	out.number ( rest / 60 % 60 ).add ( L" UTC" );

}

void ui::describe_flags ( uint32_t value, const uint32_t* bits, const wchar_t* const* labels, int32_t count, base::writer& out ) {

	bool any = false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !( value & bits [ i ] ) )
			continue;

		if ( any )
			out.add ( L", " );

		out.add ( labels [ i ] );
		any = true;

	}

	if ( !any )
		out.add ( L"none" );

}

void ui::app::draw_headers ( math::rect area ) {

	render::canvas& c = canvas;

	c.fill ( area, 0.0f, ink ( tone::BASE ) );

	if ( file.crash ) {

		float y = area.y + 28.0f;

		c.text ( file.type == loader::format::MINIDUMP ? L"Minidump" : L"Core dump", render::font::UI_STRONG, math::vec2 ( area.x + 24.0f, y ), ink ( tone::INK ) );
		y += 26.0f;

		for ( const base::text& item : file.notes ) {

			if ( y > area.bottom ( ) - 8.0f )
				break;

			c.text ( item.get ( ), render::font::MONO_SMALL, math::vec2 ( area.x + 24.0f, y ), ink ( tone::INK_SOFT ), render::align::LEFT, area.w - 48.0f );
			y += 18.0f;

		}

		return;

	}

	if ( file.type == loader::format::RAW ) {

		c.text ( L"This file didn't parse as a PE image, so there are no headers to show.", render::font::UI, math::vec2 ( area.x + 24.0f, area.y + 28.0f ), ink ( tone::INK_SOFT ) );

		return;

	}

	if ( file.type == loader::format::COM ) {

		float y = area.y + 28.0f;

		c.text ( L"DOS COM program, no header: the image loads at offset 100h of its segment", render::font::UI_STRONG, math::vec2 ( area.x + 24.0f, y ), ink ( tone::INK ) );
		y += 26.0f;

		for ( const base::text& item : file.notes ) {

			if ( y > area.bottom ( ) - 8.0f )
				break;

			c.text ( item.get ( ), render::font::MONO_SMALL, math::vec2 ( area.x + 24.0f, y ), ink ( tone::INK_SOFT ), render::align::LEFT, area.w - 48.0f );
			y += 18.0f;

		}

		return;

	}

	{

		base::list < header_row > dos_rows;

		if ( dos_header_rows ( file, dos_rows ) ) {

			draw_header_table ( area, dos_rows );

			return;

		}

	}

	if ( bin_format_of ( ) != 0 ) {

		draw_binary ( area );

		return;

	}

	c.text ( L"No headers to show for this format.", render::font::UI, math::vec2 ( area.x + 24.0f, area.y + 28.0f ), ink ( tone::INK_SOFT ) );

}

void ui::app::draw_header_table ( math::rect area, const base::list < header_row >& rows ) {

	render::canvas& c = canvas;
	float row_h = 22.0f;
	float head_h = 38.0f;
	float content = 16.0f;

	for ( const header_row& row : rows )
		content += row.kind == 0 ? head_h : row_h;

	uint64_t id = make_id ( "headers" );

	scroll_region ( id, area );
	now->headers_scroll.target -= take_wheel ( id ) * 66.0f;
	glide ( now->headers_scroll, content - area.h + 20.0f );

	float x = area.x + 24.0f;
	float x_offset = x + 250.0f;
	float x_value = x_offset + 90.0f;
	float x_meaning = x_value + 160.0f;
	float y = area.y + 12.0f - now->headers_scroll.shown;

	c.push_clip ( area );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		float cursor = y;
		int32_t stripe = 0;

		for ( const header_row& row : rows ) {

			float row_height = row.kind == 0 ? head_h : row_h;

			if ( cursor + row_height < area.y || cursor > area.bottom ( ) ) {

				cursor += row_height;
				stripe = row.kind == 0 ? 0 : stripe + 1;

				continue;

			}

			if ( row.kind == 0 ) {

				if ( pass == 1 ) {

					c.text ( row.name, render::font::HEADING, math::vec2 ( x, cursor + 22.0f ), ink ( tone::INK ) );
					c.text ( L"OFFSET", render::font::TINY, math::vec2 ( x_offset, cursor + 23.0f ), ink ( tone::INK_FAINT ) );
					c.text ( L"VALUE", render::font::TINY, math::vec2 ( x_value, cursor + 23.0f ), ink ( tone::INK_FAINT ) );
					c.text ( L"MEANING", render::font::TINY, math::vec2 ( x_meaning, cursor + 23.0f ), ink ( tone::INK_FAINT ) );

				} else
					c.fill ( math::rect ( x, cursor + row_height - 2.0f, area.w - 48.0f, 1.0f ), 0.0f, ink ( tone::LINE ) );

				cursor += row_height;
				stripe = 0;

				continue;

			}

			float cy = cursor + row_h * 0.5f;

			if ( pass == 0 ) {

				if ( stripe % 2 == 1 )
					c.fill ( math::rect ( x - 8.0f, cursor, area.w - 32.0f, row_h ), 2.0f, ink ( tone::HOVER ).fade ( 0.6f ) );

			} else {

				base::writer position;

				position.hex ( row.offset, 4 );
				c.text ( row.name, render::font::MONO, math::vec2 ( x, cy ), ink ( tone::INK ) );
				c.text ( position.text ( ), render::font::MONO_SMALL, math::vec2 ( x_offset, cy ), ink ( tone::ADDRESS ) );
				c.text ( row.value, render::font::MONO, math::vec2 ( x_value, cy ), ink ( tone::NUMBER ) );
				c.text ( row.meaning, render::font::SMALL, math::vec2 ( x_meaning, cy ), ink ( tone::INK_SOFT ), render::align::LEFT, area.right ( ) - x_meaning - 20.0f );

			}

			cursor += row_h;
			stripe++;

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "headers_bar" ), area, now->headers_scroll, content + 20.0f, area.h );

}
