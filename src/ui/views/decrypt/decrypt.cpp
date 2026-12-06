#include "ui/views/decrypt/decrypt.h"
#include "ui/views/wire/wire.h"

void ui::app::draw_decrypt ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( area.x, area.y, area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = bar.y + 4.0f;
	bool have = !wire_session.packets.empty ( );
	const wchar_t* find_label = L"Find keys";
	const wchar_t* auto_label = L"Decrypt as it arrives";
	const wchar_t* routines_label = L"Find the routine";
	const wchar_t* side_labels [ 2 ] = { L"Sent", L"Received" };
	float w = wire_chip_width ( c, find_label );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "decrypt_find" ), math::rect ( x, y + 2.0f, w, chip_h ), find_label, false, have && debugger::active ( ) ) )
		decrypt_begin ( );

	x += w + 2.0f;
	w = wire_chip_width ( c, auto_label );

	if ( gauge_chip ( make_id ( "decrypt_auto" ), math::rect ( x, y + 2.0f, w, chip_h ), auto_label, decrypt_auto, true ) )
		decrypt_auto = !decrypt_auto;

	x += w + 2.0f;
	w = wire_chip_width ( c, routines_label );

	if ( gauge_chip ( make_id ( "decrypt_routines" ), math::rect ( x, y + 2.0f, w, chip_h ), routines_label, false, file.loaded ( ) ) )
		decrypt_routines ( );

	x += w + 10.0f;

	for ( int32_t i = 0; i < 2; i++ ) {

		w = wire_chip_width ( c, side_labels [ i ] );

		if ( gauge_chip ( make_id ( "decrypt_side", i ), math::rect ( x, y + 2.0f, w, chip_h ), side_labels [ i ], decrypt_side == i, true ) )
			decrypt_side = i;

		x += w + 2.0f;

	}

	const wire::decryptor& state = decrypt_state [ decrypt_side ];
	int32_t keys = state.keys.count ( );
	int32_t key_shown = base::max ( 1, base::min ( keys, decrypt_key_rows ) );
	math::rect key_heads ( area.x, bar.bottom ( ), area.w, row_h + 4.0f );
	math::rect key_list ( area.x, key_heads.bottom ( ), area.w, row_h * static_cast < float > ( key_shown ) );
	math::rect msg_heads ( area.x, key_list.bottom ( ), area.w, row_h + 4.0f );
	float routine_h = row_h * static_cast < float > ( decrypt_routine_rows ) + row_h + 4.0f;
	math::rect routine_area ( area.x, area.bottom ( ) - routine_h, area.w, routine_h );
	math::rect msg_list ( area.x, msg_heads.bottom ( ), area.w, base::max ( routine_area.y - msg_heads.bottom ( ), row_h * 2.0f ) );
	float gap = adv * 2.0f;
	float w_kind = adv * 19.0f;
	float w_len = adv * 6.0f;
	float w_frames = adv * 12.0f;
	float w_source = adv * 13.0f;
	float w_bytes = area.w - 24.0f - w_kind - w_len - w_frames - w_source - gap * 4.0f;
	float x_kind = area.x + 12.0f;
	float x_len = x_kind + w_kind + gap;
	float x_frames = x_len + w_len + gap;
	float x_source = x_frames + w_frames + gap;
	float x_bytes = x_source + w_source + gap;

	c.fill ( key_heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( key_heads.x, key_heads.bottom ( ) - 1.0f, key_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( key_list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Cipher", render::font::SMALL, math::vec2 ( x_kind, key_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Bits", render::font::SMALL, math::vec2 ( x_len, key_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Messages", render::font::SMALL, math::vec2 ( x_frames, key_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Found at", render::font::SMALL, math::vec2 ( x_source, key_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Key", render::font::SMALL, math::vec2 ( x_bytes, key_heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	c.push_clip ( key_list );

	for ( int32_t k = 0; k < key_shown && k < keys; k++ ) {

		const wire::cipher_key& item = state.keys [ static_cast < size_t > ( keys - 1 - k ) ];
		float cy = key_list.y + static_cast < float > ( k ) * row_h + row_h * 0.5f;
		base::writer span;
		base::writer bytes;

		span.number ( item.first + 1 ).add ( L"-" ).number ( item.last + 1 );

		for ( int32_t i = 0; i < item.length; i++ )
			bytes.hex ( item.bytes [ i ], 2 );

		c.text ( wire::cipher_name ( item.kind ), render::font::MONO, math::vec2 ( x_kind, cy ), ink ( tone::FUNCTION ) );
		c.text ( base::writer ( ).number ( item.length * 8 ).text ( ), render::font::MONO, math::vec2 ( x_len, cy ), ink ( tone::NUMBER ) );
		c.text ( span.text ( ), render::font::MONO, math::vec2 ( x_frames, cy ), ink ( tone::INK ) );
		c.text ( item.source ? base::writer ( ).add ( L"0x" ).hex ( item.source ).text ( ) : L"derived", render::font::MONO, math::vec2 ( x_source, cy ), item.source ? ink ( tone::ADDRESS ) : ink ( tone::INK_FAINT ) );
		c.text ( bytes.text ( ), render::font::MONO, math::vec2 ( x_bytes, cy ), ink ( tone::INK_SOFT ), render::align::LEFT, w_bytes );

	}

	if ( !keys )
		c.text ( have ? L"No key yet. Press Find keys while the program runs, or turn on Decrypt as it arrives." : L"Capture traffic in Wire first, then come back here.", render::font::SMALL, math::vec2 ( key_list.x + 14.0f, key_list.y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, key_list.w - 28.0f );

	c.pop_clip ( );

	const base::list < wire::message_ref >& frames = decrypt_frames [ decrypt_side ];
	int32_t total = frames.count ( );
	int32_t covered_count = 0;

	for ( int32_t i = 0; i < total && i < decrypt_covered [ decrypt_side ].count ( ); i++ )
		covered_count += decrypt_covered [ decrypt_side ] [ static_cast < size_t > ( i ) ] >= 0 ? 1 : 0;

	c.fill ( msg_heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( msg_heads.x, msg_heads.y, msg_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( msg_heads.x, msg_heads.bottom ( ) - 1.0f, msg_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( base::writer ( ).number ( covered_count ).add ( L" of " ).number ( total ).add ( L" messages decrypted, newest first" ).text ( ), render::font::SMALL, math::vec2 ( msg_heads.x + 12.0f, msg_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.fill ( msg_list, 0.0f, ink ( tone::BASE ) );

	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	gauge_list ( "decrypt_messages", msg_list, decrypt_scroll, total, first, shift, doubled );

	float w_index = adv * 6.0f;
	float w_size = adv * 6.0f;
	float x_index = msg_list.x + 12.0f;
	float x_size = x_index + w_index + gap;
	float x_text = x_size + w_size + gap;

	c.push_clip ( msg_list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( msg_list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t at = total - 1 - ( first + k );
		float cy = msg_list.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;
		bool open = at < decrypt_covered [ decrypt_side ].count ( ) && decrypt_covered [ decrypt_side ] [ static_cast < size_t > ( at ) ] >= 0;
		const base::list < uint8_t >& plain = decrypt_plain [ decrypt_side ] [ static_cast < size_t > ( at ) ];
		base::writer line;
		base::writer ascii;

		if ( open ) {

			for ( int32_t i = 0; i < plain.count ( ) && i < decrypt_preview_bytes; i++ )
				line.hex ( plain [ static_cast < size_t > ( i ) ], 2 ).add ( L" " );

			for ( int32_t i = 0; i < plain.count ( ) && i < 24; i++ )
				ascii.add ( plain [ static_cast < size_t > ( i ) ] >= 32 && plain [ static_cast < size_t > ( i ) ] < 127 ? static_cast < wchar_t > ( plain [ static_cast < size_t > ( i ) ] ) : L'.' );

			line.add ( L"  " ).add ( ascii.text ( ) );

		} else
			line.add ( L"not decrypted" );

		c.text ( base::writer ( ).number ( at + 1 ).text ( ), render::font::MONO, math::vec2 ( x_index, cy ), ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).number ( open ? plain.count ( ) : frames [ static_cast < size_t > ( at ) ].bytes.count ( ) ).text ( ), render::font::MONO, math::vec2 ( x_size, cy ), ink ( tone::NUMBER ) );
		c.text ( line.text ( ), render::font::MONO, math::vec2 ( x_text, cy ), open ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, msg_list.w - x_text - 12.0f + msg_list.x );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "decrypt_bar" ), msg_list, decrypt_scroll, static_cast < float > ( total ) + 1.0f, msg_list.h / row_h );

	math::rect routine_heads ( routine_area.x, routine_area.y, routine_area.w, row_h + 4.0f );
	math::rect routine_list ( routine_area.x, routine_heads.bottom ( ), routine_area.w, routine_area.bottom ( ) - routine_heads.bottom ( ) );

	c.fill ( routine_heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( routine_heads.x, routine_heads.y, routine_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( routine_heads.x, routine_heads.bottom ( ) - 1.0f, routine_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Code that looks like encryption, from the open file", render::font::SMALL, math::vec2 ( routine_heads.x + 12.0f, routine_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.fill ( routine_list, 0.0f, ink ( tone::BASE ) );

	int32_t routines = decrypt_routine_at.count ( );
	int32_t routine_first = 0;
	float routine_shift = 0.0f;
	bool routine_doubled = false;
	int32_t picked = gauge_list ( "decrypt_routines", routine_list, decrypt_routine_scroll, routines, routine_first, routine_shift, routine_doubled );

	if ( picked >= 0 ) {

		decrypt_pick = picked;

		if ( routine_doubled )
			decrypt_jump ( );

	}

	c.push_clip ( routine_list );

	for ( int32_t k = 0; k < decrypt_routine_rows + 1 && routine_first + k < routines; k++ ) {

		int32_t at = routine_first + k;
		float cy = routine_list.y + static_cast < float > ( k ) * row_h - routine_shift + row_h * 0.5f;

		if ( at == decrypt_pick )
			c.fill ( math::rect ( routine_list.x, cy - row_h * 0.5f, routine_list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		wchar_t symbol [ 200 ];
		const wchar_t* shown = symbol_name ( decrypt_routine_at [ static_cast < size_t > ( at ) ], true, symbol, 200 ) ? symbol : L"";

		c.text ( base::writer ( ).add ( L"0x" ).hex ( decrypt_routine_at [ static_cast < size_t > ( at ) ] ).text ( ), render::font::MONO, math::vec2 ( routine_list.x + 12.0f, cy ), ink ( tone::ADDRESS ) );
		c.text ( shown, render::font::MONO, math::vec2 ( routine_list.x + 12.0f + adv * 13.0f, cy ), ink ( tone::FUNCTION ), render::align::LEFT, adv * 30.0f );
		c.text ( decrypt_routine_note [ static_cast < size_t > ( at ) ].get ( ), render::font::MONO, math::vec2 ( routine_list.x + 12.0f + adv * 45.0f, cy ), ink ( tone::INK_SOFT ), render::align::LEFT, routine_list.w - adv * 45.0f - 24.0f );

	}

	if ( !routines )
		c.text ( L"Press Find the routine to look for encryption constants and system crypto calls in the open file.", render::font::SMALL, math::vec2 ( routine_list.x + 14.0f, routine_list.y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, routine_list.w - 28.0f );

	c.pop_clip ( );

}