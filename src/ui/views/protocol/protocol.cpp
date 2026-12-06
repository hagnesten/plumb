#include "ui/views/protocol/protocol.h"
#include "ui/views/wire/wire.h"

void ui::app::draw_protocol ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float chip_h = metric::field - 4.0f;
	math::rect first_bar ( area.x, area.y, area.w, metric::field + 8.0f );
	math::rect second_bar ( area.x, first_bar.bottom ( ), area.w, metric::field + 8.0f );
	float x = area.x + 10.0f;
	float y = first_bar.y + 4.0f;
	bool have = !wire_session.packets.empty ( );
	const wchar_t* sent_label = L"Analyze sent";
	const wchar_t* received_label = L"Analyze received";
	float w = wire_chip_width ( c, sent_label );

	c.fill ( first_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( second_bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( second_bar.x, second_bar.bottom ( ) - 1.0f, second_bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( gauge_chip ( make_id ( "protocol_sent" ), math::rect ( x, y + 2.0f, w, chip_h ), sent_label, protocol_ready && protocol_outgoing, have ) )
		protocol_analyze ( true );

	x += w + 2.0f;
	w = wire_chip_width ( c, received_label );

	if ( gauge_chip ( make_id ( "protocol_received" ), math::rect ( x, y + 2.0f, w, chip_h ), received_label, protocol_ready && !protocol_outgoing, have ) )
		protocol_analyze ( false );

	x += w + 10.0f;

	const wchar_t* show_label = L"Show the sending code";

	w = wire_chip_width ( c, show_label );

	if ( gauge_chip ( make_id ( "protocol_show" ), math::rect ( x, y + 2.0f, w, chip_h ), show_label, false, protocol_ready && protocol_pick >= 0 ) )
		protocol_jump ( );

	x = area.x + 10.0f;
	y = second_bar.y + 4.0f;

	text_field ( make_id ( "protocol_target" ), protocol_target, math::rect ( x, y, protocol_target_width, metric::field ), L"Server: 127.0.0.1:47001", 0, render::font::MONO );

	x += protocol_target_width + 6.0f;

	const wchar_t* labels [ 4 ] = { L"Replay", L"Flip a byte", L"Bad length", L"Other opcode" };

	for ( int32_t i = 0; i < 4; i++ ) {

		w = wire_chip_width ( c, labels [ i ] );

		if ( gauge_chip ( make_id ( "protocol_send", i ), math::rect ( x, y + 2.0f, w, chip_h ), labels [ i ], false, protocol_ready && protocol_pick >= 0 && !protocol_waiting ) )
			protocol_send ( i );

		x += w + 2.0f;

	}

	math::rect summary ( area.x, second_bar.bottom ( ), area.w, row_h + 6.0f );
	base::writer fields;

	c.fill ( summary, 0.0f, ink ( tone::BASE ) );

	if ( protocol_ready ) {

		fields.add ( wire::prefix_name ( protocol_found.framed ? protocol_found.framing : wire::prefix::U32_LITTLE ) ).add ( protocol_found.framed ? L"   " : L" (none found)   " );

		const wire::field_guess* guessed [ 3 ] = { &protocol_found.length, &protocol_found.opcode, &protocol_found.sequence };
		const wchar_t* names [ 3 ] = { L"length", L"opcode", L"sequence" };

		for ( int32_t i = 0; i < 3; i++ ) {

			fields.add ( names [ i ] ).add ( L" " );

			if ( guessed [ i ]->found )
				fields.add ( guessed [ i ]->size == 1 ? L"u8" : ( guessed [ i ]->size == 2 ? L"u16" : L"u32" ) ).add ( L" at " ).number ( guessed [ i ]->offset ).add ( guessed [ i ]->size > 1 ? ( guessed [ i ]->big ? L" big-endian" : L" little-endian" ) : L"" );
			else
				fields.add ( L"not found" );

			fields.add ( L"   " );

		}

	} else
		fields.add ( L"Capture traffic in Wire, then press Analyze sent or Analyze received." );

	c.text ( fields.text ( ), render::font::SMALL, math::vec2 ( summary.x + 12.0f, summary.center ( ).y ), ink ( tone::INK_SOFT ), render::align::LEFT, summary.w - 24.0f );
	c.fill ( math::rect ( summary.x, summary.bottom ( ) - 1.0f, summary.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	int32_t types = protocol_found.types.count ( );
	int32_t shown = base::max ( 1, base::min ( types, 8 ) );
	math::rect heads ( area.x, summary.bottom ( ), area.w, row_h + 4.0f );
	math::rect list ( area.x, heads.bottom ( ), area.w, row_h * static_cast < float > ( shown ) );
	math::rect log_heads ( area.x, list.bottom ( ), area.w, row_h + 4.0f );
	math::rect log ( area.x, log_heads.bottom ( ), area.w, base::max ( area.bottom ( ) - log_heads.bottom ( ), row_h * 2.0f ) );
	float gap = adv * 2.0f;
	float w_op = adv * 8.0f;
	float w_count = adv * 9.0f;
	float w_size = adv * 11.0f;
	float spare = list.w - 24.0f - w_op - w_count - w_size - gap * 4.0f;
	float w_sender = math::floor ( spare * 0.4f );
	float w_origin = spare - w_sender;
	float x_op = list.x + 12.0f;
	float x_count = x_op + w_op + gap;
	float x_size = x_count + w_count + gap;
	float x_sender = x_size + w_size + gap;
	float x_origin = x_sender + w_sender + gap;

	c.fill ( heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( list, 0.0f, ink ( tone::BASE ) );
	c.text ( L"Opcode", render::font::SMALL, math::vec2 ( x_op, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Messages", render::font::SMALL, math::vec2 ( x_count, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Bytes", render::font::SMALL, math::vec2 ( x_size, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Built in", render::font::SMALL, math::vec2 ( x_sender, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Called from", render::font::SMALL, math::vec2 ( x_origin, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "protocol_types", list, protocol_scroll, types, first, shift, doubled );

	if ( picked >= 0 ) {

		protocol_pick = picked;

		if ( doubled )
			protocol_jump ( );

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < shown + 1 && first + k < types; k++ ) {

		const wire::message_type& type = protocol_found.types [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		base::writer sender;
		base::writer origin;
		base::writer size;

		if ( first + k == protocol_pick )
			c.fill ( math::rect ( list.x, ry, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		if ( !type.senders.empty ( ) )
			frame_symbol ( type.senders [ 0 ].address, 1, sender );

		if ( !type.origins.empty ( ) )
			frame_symbol ( type.origins [ 0 ].address, 1, origin );

		size.number ( type.min_size );

		if ( type.max_size != type.min_size )
			size.add ( L"-" ).number ( type.max_size );

		c.text ( base::writer ( ).add ( L"0x" ).hex ( type.opcode, 2 ).text ( ), render::font::MONO, math::vec2 ( x_op, cy ), ink ( tone::NUMBER ) );
		c.text ( base::writer ( ).number ( type.count ).text ( ), render::font::MONO, math::vec2 ( x_count, cy ), ink ( tone::INK ) );
		c.text ( size.text ( ), render::font::MONO, math::vec2 ( x_size, cy ), ink ( tone::INK_SOFT ) );
		const wchar_t* sender_text = sender.text ( );
		const wchar_t* origin_text = origin.text ( );

		for ( const wchar_t* at = sender_text; *at; at++ )
			sender_text = *at == L'!' ? at + 1 : sender_text;

		for ( const wchar_t* at = origin_text; *at; at++ )
			origin_text = *at == L'!' ? at + 1 : origin_text;

		c.text ( sender_text, render::font::MONO, math::vec2 ( x_sender, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_sender );
		c.text ( origin_text, render::font::MONO, math::vec2 ( x_origin, cy ), ink ( tone::FUNCTION ), render::align::LEFT, w_origin );

	}

	c.pop_clip ( );

	c.fill ( log_heads, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( log_heads.x, log_heads.bottom ( ) - 1.0f, log_heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Replayed to the server, newest first", render::font::SMALL, math::vec2 ( log_heads.x + 12.0f, log_heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.fill ( log, 0.0f, ink ( tone::BASE ) );
	c.push_clip ( log );

	int32_t lines = protocol_log.count ( );

	for ( int32_t k = 0; k < static_cast < int32_t > ( log.h / row_h ) + 1 && k < lines; k++ ) {

		float cy = log.y + static_cast < float > ( k ) * row_h + row_h * 0.5f;

		c.text ( protocol_log [ static_cast < size_t > ( lines - 1 - k ) ].get ( ), render::font::MONO, math::vec2 ( log.x + 12.0f, cy ), ink ( tone::INK ), render::align::LEFT, log.w - 24.0f );

	}

	if ( !lines )
		c.text ( L"Pick a message type, type the server as host:port and press Replay or one of the mutations.", render::font::SMALL, math::vec2 ( log.x + 14.0f, log.y + 14.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, log.w - 28.0f );

	c.pop_clip ( );

}