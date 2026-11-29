#include "ui/tools/search/scanner/scanner.h"
#include "ui/style/icons/icons.h"
#include "debugger/control/session/session.h"
#include "debugger/target/memory/memory.h"
#include "debugger/target/regions/regions.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

const wchar_t* const ui::scan_kind_labels [ 7 ] = { L"4 bytes", L"8 bytes", L"Float", L"Double", L"Text", L"Byte", L"2 bytes" };

const int32_t ui::scan_kind_sizes [ 7 ] = { 4, 8, 4, 8, 0, 1, 2 };

const int32_t ui::scan_kind_steps [ 7 ] = { 4, 8, 4, 8, 1, 1, 2 };

const wchar_t* const ui::scan_rule_labels [ 5 ] = { L"Exact value", L"Changed", L"Unchanged", L"Increased", L"Decreased" };

double ui::scan_as_real ( int32_t kind, uint64_t bits ) {

	if ( kind == 2 ) {

		float value = 0.0f;
		uint32_t low = static_cast < uint32_t > ( bits );

		__builtin_memcpy ( &value, &low, 4 );

		return static_cast < double > ( value );

	}

	double value = 0.0;

	__builtin_memcpy ( &value, &bits, 8 );

	return value;

}

int64_t ui::scan_as_signed ( int32_t kind, uint64_t bits ) {

	switch ( kind ) {

		case 0: return static_cast < int32_t > ( static_cast < uint32_t > ( bits ) );
		case 5: return static_cast < int8_t > ( static_cast < uint8_t > ( bits ) );
		case 6: return static_cast < int16_t > ( static_cast < uint16_t > ( bits ) );
		default: return static_cast < int64_t > ( bits );

	}

}

bool ui::app::scan_value ( uint64_t& bits, int32_t& size ) const {

	bits = 0;
	size = scan_kind_sizes [ scan_kind ];

	if ( scan_kind == 4 ) {

		size = scan_field.length;

		return size > 0;

	}

	wchar_t text [ 256 ];

	for ( int32_t i = 0; i <= scan_field.length && i < 255; i++ )
		text [ i ] = i < scan_field.length ? scan_field.text [ i ] : 0;

	if ( scan_kind == 2 || scan_kind == 3 ) {

		double real = 0.0;

		if ( !base::parse_real ( text, real ) )
			return false;

		if ( scan_kind == 2 ) {

			float narrow = static_cast < float > ( real );
			uint32_t low = 0;

			__builtin_memcpy ( &low, &narrow, 4 );
			bits = low;

		} else
			__builtin_memcpy ( &bits, &real, 8 );

		return true;

	}

	int64_t number = 0;

	if ( !base::parse_integer ( text, number ) )
		return false;

	bits = static_cast < uint64_t > ( number );

	if ( size < 8 )
		bits &= ( 1ull << ( size * 8 ) ) - 1;

	return true;

}

bool ui::app::scan_matches ( const uint8_t* now_bytes, uint64_t previous, uint64_t wanted, int32_t size ) const {

	if ( scan_kind == 4 ) {

		for ( int32_t i = 0; i < size; i++ ) {

			if ( now_bytes [ i ] != static_cast < uint8_t > ( scan_field.text [ i ] ) )
				return false;

		}

		return true;

	}

	uint64_t current = 0;

	__builtin_memcpy ( &current, now_bytes, static_cast < size_t > ( size ) );

	bool real = scan_kind == 2 || scan_kind == 3;
	int32_t rule = scan_started ? scan_rule : 0;

	if ( rule == 0 ) {

		if ( !real )
			return current == wanted;

		double a = scan_as_real ( scan_kind, current );
		double b = scan_as_real ( scan_kind, wanted );
		double gap = a > b ? a - b : b - a;
		double scale = b < 0.0 ? -b : b;

		return gap <= ( scale * 1e-6 > 1e-4 ? scale * 1e-6 : 1e-4 );

	}

	if ( rule == 1 )
		return current != previous;

	if ( rule == 2 )
		return current == previous;

	if ( real )
		return rule == 3 ? scan_as_real ( scan_kind, current ) > scan_as_real ( scan_kind, previous ) : scan_as_real ( scan_kind, current ) < scan_as_real ( scan_kind, previous );

	return rule == 3 ? scan_as_signed ( scan_kind, current ) > scan_as_signed ( scan_kind, previous ) : scan_as_signed ( scan_kind, current ) < scan_as_signed ( scan_kind, previous );

}

void ui::app::scan_memory ( bool first ) {

	uint64_t wanted = 0;
	int32_t size = 0;
	bool needs_value = first || scan_rule == 0;
	double started = base::seconds ( );

	if ( !debugger::active ( ) ) {

		scan_status.set ( L"Start or attach to a process first." );

		return;

	}

	if ( !scan_value ( wanted, size ) && needs_value ) {

		scan_status.set ( scan_kind == 4 ? L"Type the text to look for." : L"Type a number to look for, like 100, -5, 0x1F or 2.5." );

		return;

	}

	if ( scan_kind != 4 )
		size = scan_kind_sizes [ scan_kind ];

	if ( first ) {

		base::list < debugger::memory_region > areas;
		base::list < uint8_t > chunk;
		uint64_t scanned = 0;
		int32_t step = scan_kind_steps [ scan_kind ];

		scan_hits.clear ( );
		scan_started = false;
		debugger::regions ( areas );
		chunk.resize ( 1 << 20 );

		for ( const debugger::memory_region& area : areas ) {

			if ( !area.writable || scanned >= scan_byte_budget || scan_hits.count ( ) >= scan_hit_limit )
				continue;

			for ( uint64_t at = 0; at < area.size && scan_hits.count ( ) < scan_hit_limit; at += chunk.size ( ) ) {

				uint64_t take = base::min ( static_cast < uint64_t > ( chunk.size ( ) ), area.size - at );

				if ( take < static_cast < uint64_t > ( size ) || !debugger::read_memory ( area.base + at, chunk.data ( ), static_cast < size_t > ( take ) ) )
					continue;

				scanned += take;

				for ( uint64_t p = 0; p + static_cast < uint64_t > ( size ) <= take && scan_hits.count ( ) < scan_hit_limit; p += static_cast < uint64_t > ( step ) ) {

					if ( !scan_matches ( chunk.data ( ) + p, 0, wanted, size ) )
						continue;

					scan_hit& hit = scan_hits.emplace ( );

					hit.address = area.base + at + p;
					__builtin_memcpy ( &hit.value, chunk.data ( ) + p, static_cast < size_t > ( size < 8 ? size : 8 ) );
					hit.previous = hit.value;

				}

			}

		}

		scan_total = scanned;
		scan_started = true;

	} else {

		int32_t kept = 0;

		for ( int32_t i = 0; i < scan_hits.count ( ); i++ ) {

			scan_hit hit = scan_hits [ static_cast < size_t > ( i ) ];
			uint8_t bytes [ 256 ] = { };
			int32_t width = scan_kind == 4 ? base::min ( size, 256 ) : size;

			if ( !debugger::read_memory ( hit.address, bytes, static_cast < size_t > ( width ) ) )
				continue;

			if ( !scan_matches ( bytes, hit.value, wanted, width ) )
				continue;

			hit.previous = hit.value;
			hit.value = 0;
			__builtin_memcpy ( &hit.value, bytes, static_cast < size_t > ( width < 8 ? width : 8 ) );
			scan_hits [ static_cast < size_t > ( kept++ ) ] = hit;

		}

		scan_hits.resize ( static_cast < size_t > ( kept ) );

	}

	scan_scroll = scroller ( );

	base::writer line;

	line.grouped ( static_cast < uint64_t > ( scan_hits.count ( ) ) ).add ( scan_hits.count ( ) == 1 ? L" result" : L" results" );

	if ( scan_hits.count ( ) >= scan_hit_limit )
		line.add ( L" (stopped at the limit, narrow it down with Next scan)" );

	if ( first && scan_total >= ( 1ull << 20 ) )
		line.add ( L" in " ).grouped ( scan_total >> 20 ).add ( L" MB of writable memory" );
	else if ( first )
		line.add ( L" in " ).grouped ( ( scan_total + 1023 ) >> 10 ).add ( L" KB of writable memory" );

	line.add ( L", " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 0 ).add ( L" ms" );
	scan_status.set ( line.text ( ) );
	pending = base::max ( pending, 2 );

}

void ui::app::draw_scanner ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect bar ( area.x, area.y, area.w, metric::header );
	float x = area.x + 10.0f;
	float cy = bar.center ( ).y;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Gauge", render::font::SMALL_STRONG, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) );
	x += 64.0f;

	for ( int32_t i = 0; i < 7; i++ ) {

		float w = c.measure ( scan_kind_labels [ i ], render::font::SMALL ) + 16.0f;
		math::rect chip ( x, bar.y + 3.0f, w, bar.h - 6.0f );
		uint64_t chip_id = make_id ( "scan_kind", i );
		widget& item = state ( chip_id );
		bool picked = scan_kind == i;

		if ( interact ( chip_id, chip, item ) && !scan_started )
			scan_kind = i;

		c.fill ( chip, metric::radius, picked ? ink ( tone::ACCENT_SOFT ) : ( item.hover > 0.5f ? ink ( tone::HOVER ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) );
		c.text ( scan_kind_labels [ i ], render::font::SMALL, math::vec2 ( chip.center ( ).x, cy ), picked ? ink ( tone::INK ) : ( scan_started ? ink ( tone::INK_FAINT ) : ink ( tone::INK_SOFT ) ), render::align::CENTER );
		x += w + 2.0f;

	}

	math::rect controls ( area.x + 10.0f, bar.bottom ( ) + 4.0f, area.w - 20.0f, metric::field );
	math::rect value_area ( controls.x, controls.y, base::min ( 260.0f, controls.w * 0.35f ), controls.h );
	float bx = value_area.right ( ) + 8.0f;

	if ( text_field ( make_id ( "scan_value" ), scan_field, value_area, scan_kind == 4 ? L"Text to find" : L"Value, like 100 or 0x64", icons::SEARCH, render::font::MONO ) )
		scan_memory ( !scan_started );

	if ( button ( make_id ( "scan_first" ), math::rect ( bx, controls.y, 92.0f, controls.h ), scan_started ? L"New scan" : L"First scan", 0, !scan_started ) ) {

		if ( scan_started ) {

			scan_started = false;
			scan_hits.clear ( );
			scan_status.set ( L"" );

		} else
			scan_memory ( true );

	}

	bx += 100.0f;

	if ( scan_started && button ( make_id ( "scan_next" ), math::rect ( bx, controls.y, 92.0f, controls.h ), L"Next scan", 0, true ) )
		scan_memory ( false );

	bx += 104.0f;

	if ( scan_started ) {

		for ( int32_t i = 0; i < 5; i++ ) {

			float w = c.measure ( scan_rule_labels [ i ], render::font::SMALL ) + 16.0f;
			math::rect chip ( bx, controls.y + 2.0f, w, controls.h - 4.0f );
			uint64_t chip_id = make_id ( "scan_rule", i );
			widget& item = state ( chip_id );
			bool picked = scan_rule == i;

			if ( interact ( chip_id, chip, item ) )
				scan_rule = i;

			c.fill ( chip, metric::radius, picked ? ink ( tone::ACCENT_SOFT ) : ( item.hover > 0.5f ? ink ( tone::HOVER ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) );
			c.text ( scan_rule_labels [ i ], render::font::SMALL, math::vec2 ( chip.center ( ).x, chip.center ( ).y ), picked ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::CENTER );
			bx += w + 2.0f;

		}

	}

	if ( !scan_status.empty ( ) )
		c.text ( scan_status.get ( ), render::font::SMALL, math::vec2 ( area.right ( ) - 12.0f, cy ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	math::rect list ( area.x, controls.bottom ( ) + 6.0f, area.w, area.bottom ( ) - controls.bottom ( ) - 6.0f );
	uint64_t id = make_id ( "scan_list" );
	widget& surface = state ( id );
	float visible = list.h / row_h;
	int32_t total = scan_hits.count ( );

	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	scroll_region ( id, list );
	scan_scroll.target -= take_wheel ( id ) * 3.0f;
	glide ( scan_scroll, static_cast < float > ( total ) - visible + 1.0f, row_h );

	float offset = base::max ( scan_scroll.shown, 0.0f );
	int32_t first = static_cast < int32_t > ( offset );
	float shift = ( offset - static_cast < float > ( first ) ) * row_h;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;

	if ( interact ( id, list, surface ) ) {

		int32_t picked = first + static_cast < int32_t > ( ( mouse.y - list.y + shift ) / row_h );

		if ( picked >= 0 && picked < total )
			memory_go ( scan_hits [ static_cast < size_t > ( picked ) ].address, true );

	}

	c.push_clip ( list );

	if ( !total && scan_started )
		c.text ( L"No matches. Start a new scan with a different value or type.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( visible ) + 2 && first + k < total; k++ ) {

		const scan_hit& hit = scan_hits [ static_cast < size_t > ( first + k ) ];
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		int32_t width = scan_kind == 4 ? 0 : scan_kind_sizes [ scan_kind ];
		uint64_t live = hit.value;
		uint8_t bytes [ 8 ] = { };

		if ( width && debugger::peek ( hit.address, bytes, static_cast < size_t > ( width ) ) ) {

			live = 0;
			__builtin_memcpy ( &live, bytes, static_cast < size_t > ( width ) );

		}

		base::writer where;
		base::writer now_text;
		base::writer before;
		base::writer note;

		where.hex ( hit.address, debug_state.wide ? 12 : 8 );

		if ( scan_kind == 2 || scan_kind == 3 ) {

			now_text.fixed ( scan_as_real ( scan_kind, live ), 4 );
			before.fixed ( scan_as_real ( scan_kind, hit.previous ), 4 );

		} else if ( scan_kind == 4 ) {

			now_text.add ( L"\"" );

			for ( int32_t i = 0; i < scan_field.length && i < 24; i++ )
				now_text.add ( scan_field.text [ i ] );

			now_text.add ( L"\"" );

		} else {

			now_text.number ( scan_as_signed ( scan_kind, live ) );
			before.number ( scan_as_signed ( scan_kind, hit.previous ) );

		}

		describe_pointer ( hit.address, note );

		c.text ( where.text ( ), render::font::MONO, math::vec2 ( list.x + 14.0f, ry ), ink ( tone::ADDRESS ) );
		c.text ( now_text.text ( ), render::font::MONO, math::vec2 ( list.x + 14.0f + adv * 16.0f, ry ), live != hit.value ? ink ( tone::WARNING ) : ink ( tone::NUMBER ) );
		c.text ( before.text ( ), render::font::MONO, math::vec2 ( list.x + 14.0f + adv * 34.0f, ry ), ink ( tone::INK_FAINT ) );

		if ( note.size ( ) )
			c.text ( note.text ( ), render::font::MONO, math::vec2 ( list.x + 14.0f + adv * 52.0f, ry ), ink ( tone::FUNCTION ), render::align::LEFT, list.right ( ) - list.x - adv * 52.0f - 30.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "scan_bar" ), list, scan_scroll, static_cast < float > ( total ) + 1.0f, visible );

}
