#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"
#include "ui/tools/analysis/sources/sources.h"
#include "debugger/control/session/session.h"
#include "wire/schema/printer/printer.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

float ui::wire_chip_width ( render::canvas& c, const wchar_t* label ) {

	return math::ceil ( c.measure ( label, render::font::SMALL ) ) + 16.0f;

}

void ui::app::draw_wire_bar ( math::rect area ) {

	render::canvas& c = canvas;
	float x = area.x + 10.0f;
	float y = area.y + 4.0f;
	float chip_h = metric::field - 4.0f;
	const wchar_t* capture_label = wire_on ? L"Stop capture" : L"Capture";
	const wchar_t* compare_label = wire_comparing ? L"End compare" : L"Compare with saved";
	const wchar_t* right_labels [ 5 ] = { L"Save", compare_label, L"Export text", L"Export JSON", wire_edit_packet == wire_pick && wire_picked ( ) ? L"Resend edited" : L"Resend" };
	float right_w = 0.0f;

	for ( const wchar_t* label : right_labels )
		right_w += wire_chip_width ( c, label ) + 2.0f;

	float left_w = wire_chip_width ( c, capture_label ) + 2.0f + wire_chip_width ( c, L"Clear" ) + 10.0f + 260.0f + 12.0f;
	bool wrapped = left_w + right_w + 20.0f > area.w;

	if ( gauge_chip ( make_id ( "wire_capture" ), math::rect ( x, y + 2.0f, wire_chip_width ( c, capture_label ), chip_h ), capture_label, wire_on, true ) )
		wire_toggle ( );

	x += wire_chip_width ( c, capture_label ) + 2.0f;

	if ( gauge_chip ( make_id ( "wire_clear" ), math::rect ( x, y + 2.0f, wire_chip_width ( c, L"Clear" ), chip_h ), L"Clear", false, !wire_session.packets.empty ( ) ) )
		wire_clear ( );

	x += wire_chip_width ( c, L"Clear" ) + 10.0f;
	text_field ( make_id ( "wire_filter" ), wire_filter, math::rect ( x, y, 260.0f, metric::field ), L"Filter: out, recv, size>100, socket:1A4, text", icons::FILTER, render::font::UI );

	float rx = wrapped ? area.x + 10.0f : area.right ( ) - 10.0f - right_w;
	float ry = wrapped ? y + metric::field + 2.0f : y + 2.0f;
	bool have = !wire_session.packets.empty ( );
	const wire::packet* picked = wire_picked ( );

	for ( int32_t i = 0; i < 5; i++ ) {

		float w = wire_chip_width ( c, right_labels [ i ] );
		bool enabled = i == 1 ? ( have || wire_comparing ) : ( i == 4 ? picked && debugger::active ( ) : have );
		const wchar_t* label = right_labels [ i ];

		if ( gauge_chip ( make_id ( "wire_action", i ), math::rect ( rx, ry, w, chip_h ), label, i == 1 && wire_comparing, enabled ) ) {

			if ( i == 0 )
				wire_save ( );
			else if ( i == 1 )
				wire_compare ( );
			else if ( i == 2 || i == 3 )
				wire_export ( i == 3 );
			else
				wire_resend ( wire_edit_packet == wire_pick );

		}

		rx += w + 2.0f;

	}

}

void ui::app::measure_wire_columns ( wire_columns& out ) {

	render::canvas& c = canvas;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	int32_t serial_digits = 1;
	int32_t socket_digits = 2;
	int32_t size_digits = 4;
	int32_t time_digits = 5;
	float call = c.measure ( L"Call", render::font::SMALL );
	float format = c.measure ( L"Format", render::font::SMALL );

	for ( int32_t i = 0; i < wire_session.packets.count ( ); i++ ) {

		const wire::packet& item = wire_session.packets [ static_cast < size_t > ( i ) ];
		base::writer serial;
		base::writer socket;
		base::writer size;
		base::writer time;

		serial.number ( item.serial );
		socket.hex ( item.socket );
		size.number ( item.bytes.count ( ) );
		time.fixed ( item.time, 3 );
		serial_digits = base::max ( serial_digits, serial.size ( ) );
		socket_digits = base::max ( socket_digits, socket.size ( ) );
		size_digits = base::max ( size_digits, size.size ( ) );
		time_digits = base::max ( time_digits, time.size ( ) );

		float call_w = c.measure ( wire::api_name ( item.call ), render::font::MONO );

		if ( item.replayed )
			call_w += 6.0f + c.measure ( L"resent", render::font::SMALL );

		call = base::max ( call, call_w );

		if ( i < wire_kinds.count ( ) )
			format = base::max ( format, c.measure ( wire::format_name ( static_cast < wire::format > ( wire_kinds [ static_cast < size_t > ( i ) ] ) ), render::font::SMALL ) );

	}

	out.index = math::ceil ( adv * static_cast < float > ( base::max ( serial_digits, 1 ) ) ) + wire_column_gap;
	out.compare = wire_comparing ? math::ceil ( c.measure ( L"only saved", render::font::SMALL ) ) + wire_column_gap : 0.0f;
	out.time = math::ceil ( adv * static_cast < float > ( time_digits ) ) + wire_column_gap;
	out.dir = math::ceil ( c.measure ( L"out", render::font::SMALL ) ) + wire_column_gap;
	out.call = math::ceil ( call ) + wire_column_gap;
	out.socket = math::ceil ( base::max ( adv * static_cast < float > ( socket_digits ), c.measure ( L"Socket", render::font::SMALL ) ) ) + wire_column_gap;
	out.size = math::ceil ( base::max ( adv * static_cast < float > ( size_digits ), c.measure ( L"Size", render::font::SMALL ) ) ) + wire_column_gap;
	out.format = math::ceil ( format ) + wire_column_gap;
	out.total = 12.0f + out.index + out.compare + out.time + out.dir + out.call + out.socket + out.size + out.format + 16.0f;

}

void ui::app::draw_wire_list ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	math::rect heads ( area.x, area.y, area.w, row_h + 4.0f );
	math::rect list ( area.x, heads.bottom ( ), area.w, area.bottom ( ) - heads.bottom ( ) );
	wire_columns columns;

	measure_wire_columns ( columns );

	float x_index = area.x + 12.0f;
	float x_compare = x_index + columns.index;
	float x_time = x_compare + columns.compare;
	float x_dir = x_time + columns.time;
	float x_call = x_dir + columns.dir;
	float x_socket = x_call + columns.call;
	float x_size = x_socket + columns.socket;
	float x_kind = x_size + columns.size;
	float x_data = x_kind + columns.format;
	float hy = heads.center ( ).y;

	wire_refilter ( );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"#", render::font::SMALL, math::vec2 ( x_index, hy ), ink ( tone::INK_FAINT ) );

	if ( wire_comparing )
		c.text ( L"Compared", render::font::SMALL, math::vec2 ( x_compare, hy ), ink ( tone::INK_FAINT ) );

	c.text ( L"Time", render::font::SMALL, math::vec2 ( x_time, hy ), ink ( tone::INK_FAINT ) );
	c.text ( L"Dir", render::font::SMALL, math::vec2 ( x_dir, hy ), ink ( tone::INK_FAINT ) );
	c.text ( L"Call", render::font::SMALL, math::vec2 ( x_call, hy ), ink ( tone::INK_FAINT ) );
	c.text ( L"Socket", render::font::SMALL, math::vec2 ( x_socket, hy ), ink ( tone::INK_FAINT ) );
	c.text ( L"Size", render::font::SMALL, math::vec2 ( x_size, hy ), ink ( tone::INK_FAINT ) );
	c.text ( L"Format", render::font::SMALL, math::vec2 ( x_kind, hy ), ink ( tone::INK_FAINT ) );

	if ( x_data < area.right ( ) - 60.0f )
		c.text ( L"Data", render::font::SMALL, math::vec2 ( x_data, hy ), ink ( tone::INK_FAINT ) );

	int32_t total = wire_shown.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t clicked = gauge_list ( "wire_packets", list, wire_scroll, total, first, shift, doubled );

	if ( clicked >= 0 ) {

		int32_t index = wire_comparing ? wire_pairs [ static_cast < size_t > ( wire_shown [ static_cast < size_t > ( clicked ) ] ) ].left : wire_shown [ static_cast < size_t > ( clicked ) ];

		if ( index >= 0 ) {

			wire_pick = index;
			wire_frame = -1;
			wire_cursor = -1;

			if ( doubled && wire_session.packets [ static_cast < size_t > ( index ) ].depth > 0 )
				wire_jump ( wire_session.packets [ static_cast < size_t > ( index ) ].stack [ 0 ] );

		}

	}

	c.push_clip ( list );

	if ( !total ) {

		const wchar_t* hint = wire_session.packets.empty ( ) ? ( wire_on ? L"Waiting for packets. Run the program under the debugger (F9) and let it talk." : L"Press Capture, then start or attach the debugger. Wire hooks send, recv, WSASend, WSARecv, sendto, recvfrom, SSL_write, SSL_read, EncryptMessage and DecryptMessage." ) : L"No packet matches the filter.";

		c.paragraph ( hint, render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 12.0f ), list.w - 28.0f, ink ( tone::INK_FAINT ) );

	}

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = wire_shown [ static_cast < size_t > ( first + k ) ];
		const wire::packet_pair* pair = wire_comparing ? &wire_pairs [ static_cast < size_t > ( row ) ] : nullptr;
		int32_t index = pair ? pair->left : row;
		const wire::packet* item = index >= 0 ? &wire_session.packets [ static_cast < size_t > ( index ) ] : ( pair && pair->right >= 0 ? &wire_other.packets [ static_cast < size_t > ( pair->right ) ] : nullptr );
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;

		if ( !item )
			continue;

		if ( index >= 0 && index == wire_pick )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		render::color dim = index < 0 ? ink ( tone::INK_FAINT ) : ink ( tone::INK );
		base::writer number;
		base::writer time;
		base::writer socket;
		base::writer size;

		number.number ( index >= 0 ? item->serial : pair->right );
		time.fixed ( item->time, 3 );
		socket.hex ( item->socket );
		size.number ( item->bytes.count ( ) );
		c.text ( number.text ( ), render::font::MONO, math::vec2 ( x_index, ry ), ink ( tone::INK_FAINT ) );

		if ( pair ) {

			base::writer state;
			tone shade = tone::INK_FAINT;

			if ( pair->left < 0 ) {

				state.add ( L"only saved" );
				shade = tone::DANGER;

			} else if ( pair->right < 0 ) {

				state.add ( L"only here" );
				shade = tone::SUCCESS;

			} else if ( pair->changed ) {

				state.add ( L"changed " ).number ( pair->changed );
				shade = tone::WARNING;

			} else
				state.add ( L"same" );

			c.text ( state.text ( ), render::font::SMALL, math::vec2 ( x_compare, ry ), ink ( shade ) );

		}

		c.text ( time.text ( ), render::font::MONO, math::vec2 ( x_time, ry ), ink ( tone::NUMBER ) );
		c.text ( item->outgoing ? L"out" : L"in", render::font::SMALL, math::vec2 ( x_dir, ry ), item->outgoing ? ink ( tone::ACCENT ) : ink ( tone::SUCCESS ) );
		float call_w = c.text ( wire::api_name ( item->call ), render::font::MONO, math::vec2 ( x_call, ry ), ink ( tone::FUNCTION ) );

		if ( item->replayed )
			c.text ( L"resent", render::font::SMALL, math::vec2 ( x_call + call_w + 6.0f, ry ), ink ( tone::WARNING ), render::align::LEFT, x_socket - x_call - call_w - 12.0f );
		c.text ( socket.text ( ), render::font::MONO, math::vec2 ( x_socket, ry ), ink ( tone::ADDRESS ) );
		c.text ( size.text ( ), render::font::MONO, math::vec2 ( x_size, ry ), dim );

		if ( index >= 0 && index < wire_kinds.count ( ) )
			c.text ( wire::format_name ( static_cast < wire::format > ( wire_kinds [ static_cast < size_t > ( index ) ] ) ), render::font::SMALL, math::vec2 ( x_kind, ry ), ink ( tone::TYPE ), render::align::LEFT, list.right ( ) - x_kind - 10.0f );

		if ( x_data < list.right ( ) - 60.0f ) {

			wchar_t preview [ 97 ];
			int32_t length = 0;

			for ( int32_t i = 0; i < item->bytes.count ( ) && length < 96; i++ ) {

				uint8_t b = item->bytes [ static_cast < size_t > ( i ) ];

				preview [ length++ ] = b >= 0x20 && b < 0x7F ? static_cast < wchar_t > ( b ) : L'.';

			}

			preview [ length ] = 0;
			c.text ( preview, render::font::MONO, math::vec2 ( x_data, ry ), ink ( tone::INK_SOFT ), render::align::LEFT, list.right ( ) - x_data - 16.0f );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "wire_packets_bar" ), list, wire_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_wire_tree ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	float x = area.x + 10.0f;
	float y = area.y + 4.0f;
	static const wire::format order [ 11 ] = { wire::format::COUNT, wire::format::RAW, wire::format::TEXT, wire::format::JSON, wire::format::PROTOBUF, wire::format::MSGPACK, wire::format::CBOR, wire::format::BSON, wire::format::FRAMED, wire::format::HTTP, wire::format::WEBSOCKET };

	for ( int32_t i = 0; i < 11; i++ ) {

		static const wchar_t* const short_names [ 11 ] = { L"Auto", L"Raw", L"Text", L"JSON", L"Protobuf", L"MsgPack", L"CBOR", L"BSON", L"Framed", L"HTTP", L"WS" };
		const wchar_t* label = short_names [ i ];
		float w = math::ceil ( c.measure ( label, render::font::SMALL ) ) + 12.0f;

		if ( x + w > area.right ( ) - 10.0f ) {

			x = area.x + 10.0f;
			y += chip_h + 2.0f;

		}

		if ( gauge_chip ( make_id ( "wire_format", i ), math::rect ( x, y, w, chip_h ), label, wire_forced == order [ i ], wire_picked ( ) != nullptr ) ) {

			wire_forced = order [ i ];
			wire_tree_packet = -1;

		}

		x += w + 1.0f;

	}

	math::rect list ( area.x, y + chip_h + 4.0f, area.w, area.bottom ( ) - y - chip_h - 4.0f );

	c.fill ( math::rect ( list.x, list.y - 1.0f, list.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	wire_decode_pick ( );

	int32_t total = wire_tree.nodes.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t clicked = gauge_list ( "wire_tree", list, wire_tree_scroll, total, first, shift, doubled );

	if ( clicked >= 0 ) {

		wire_node = clicked;

		const wire::node& item = wire_tree.nodes [ static_cast < size_t > ( clicked ) ];
		int32_t bytes_per_row = 16;

		wire_hex_scroll.target = static_cast < float > ( item.start / bytes_per_row ) - 1.0f;

	}

	c.push_clip ( list );

	if ( !wire_picked ( ) )
		c.text ( L"Pick a packet to decode it.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 14.0f ), ink ( tone::INK_FAINT ) );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		const wire::node& item = wire_tree.nodes [ static_cast < size_t > ( row ) ];
		float y_row = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y_row + row_h * 0.5f;
		float indent = list.x + 14.0f + static_cast < float > ( item.depth ) * 16.0f;

		if ( row == wire_node )
			c.fill ( math::rect ( list.x, y_row, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		float label_w = c.text ( item.label.get ( ), render::font::MONO, math::vec2 ( indent, ry ), ink ( tone::NAME ), render::align::LEFT, list.w * 0.45f );

		c.text ( item.value.get ( ), render::font::MONO, math::vec2 ( indent + label_w + 12.0f, ry ), ink ( tone::STRING ), render::align::LEFT, list.right ( ) - indent - label_w - 28.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "wire_tree_bar" ), list, wire_tree_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void ui::app::draw_wire_hex ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::code_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	const wire::packet* item = wire_picked ( );
	math::rect caption ( area.x, area.y, area.w, metric::list_row );
	math::rect list ( area.x, caption.bottom ( ), area.w, area.bottom ( ) - caption.bottom ( ) - metric::list_row );
	math::rect footer ( area.x, list.bottom ( ), area.w, metric::list_row );

	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Bytes", render::font::SMALL_STRONG, math::vec2 ( area.x + 12.0f, caption.center ( ).y ), ink ( tone::INK_SOFT ) );

	if ( !item )
		return;

	bool edited = wire_edit_packet == wire_pick;
	const base::list < uint8_t >& bytes = edited ? wire_edit : item->bytes;
	int32_t count = bytes.count ( );
	int32_t rows = ( count + 15 ) / 16;
	base::writer note;

	note.number ( count ).add ( count == 1 ? L" byte" : L" bytes" ).add ( item->truncated ? L", cut at 1 MB" : L"" ).add ( !item->writers.empty ( ) ? L", writers from the run trace" : L"" ).add ( edited ? L", edited: type hex to change, Resend edited sends it" : L", click a byte to edit" );
	c.text ( note.text ( ), render::font::SMALL, math::vec2 ( area.right ( ) - 14.0f, caption.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, area.w - 80.0f );

	uint64_t id = make_id ( "wire_hex" );
	widget& surface = state ( id );
	float visible = list.h / row_h;

	scroll_region ( id, list );
	wire_hex_scroll.target -= take_wheel ( id ) * 3.0f;
	glide ( wire_hex_scroll, static_cast < float > ( rows ) - visible + 1.0f, row_h );
	interact ( id, list, surface );

	float offset = base::max ( wire_hex_scroll.shown, 0.0f );
	int32_t first = static_cast < int32_t > ( offset );
	float shift = ( offset - static_cast < float > ( first ) ) * row_h;
	float x_offset = list.x + 12.0f;
	float x_hex = x_offset + adv * 6.0f;
	float x_text = x_hex + adv * 49.0f;
	int32_t hovered = -1;
	int32_t node_start = wire_node >= 0 && wire_node < wire_tree.nodes.count ( ) ? wire_tree.nodes [ static_cast < size_t > ( wire_node ) ].start : -1;
	int32_t node_end = node_start >= 0 ? node_start + wire_tree.nodes [ static_cast < size_t > ( wire_node ) ].length : -1;

	if ( list.contains ( mouse ) ) {

		int32_t row = first + static_cast < int32_t > ( ( mouse.y - list.y + shift ) / row_h );
		int32_t column = -1;

		if ( mouse.x >= x_hex && mouse.x < x_hex + adv * 48.0f )
			column = static_cast < int32_t > ( ( mouse.x - x_hex ) / ( adv * 3.0f ) );
		else if ( mouse.x >= x_text && mouse.x < x_text + adv * 16.0f )
			column = static_cast < int32_t > ( ( mouse.x - x_text ) / adv );

		if ( column >= 0 && column < 16 && row * 16 + column < count )
			hovered = row * 16 + column;

	}

	if ( active_id == id && press_event && hovered >= 0 ) {

		if ( double_event && hovered < item->writers.count ( ) && item->writers [ static_cast < size_t > ( hovered ) ] )
			wire_jump ( item->writers [ static_cast < size_t > ( hovered ) ] );
		else {

			wire_cursor = hovered;
			wire_low_nibble = false;

			if ( wire_edit_packet != wire_pick ) {

				wire_edit = item->bytes;
				wire_edit_packet = wire_pick;

			}

		}

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( visible ) + 2 && first + k < rows; k++ ) {

		int32_t row = first + k;
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		base::writer where;

		where.hex ( static_cast < uint64_t > ( row * 16 ), 4 );
		c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_offset, ry ), ink ( tone::ADDRESS ) );

		for ( int32_t col = 0; col < 16; col++ ) {

			int32_t at = row * 16 + col;

			if ( at >= count )
				break;

			uint8_t b = bytes [ static_cast < size_t > ( at ) ];
			bool changed = edited && at < item->bytes.count ( ) && item->bytes [ static_cast < size_t > ( at ) ] != b;
			bool written = at < item->writers.count ( ) && item->writers [ static_cast < size_t > ( at ) ];
			float hx = x_hex + static_cast < float > ( col ) * adv * 3.0f;
			float tx = x_text + static_cast < float > ( col ) * adv;
			wchar_t pair [ 3 ] = { L"0123456789ABCDEF" [ b >> 4 ], L"0123456789ABCDEF" [ b & 15 ], 0 };
			wchar_t glyph [ 2 ] = { b >= 0x20 && b < 0x7F ? static_cast < wchar_t > ( b ) : L'.', 0 };

			if ( at >= node_start && at < node_end ) {

				c.fill ( math::rect ( hx - 2.0f, y + 1.0f, adv * 2.0f + 4.0f, row_h - 2.0f ), metric::radius, ink ( tone::ACCENT_SOFT ) );
				c.fill ( math::rect ( tx, y + 1.0f, adv, row_h - 2.0f ), 0.0f, ink ( tone::ACCENT_SOFT ) );

			}

			if ( at == wire_cursor && edited )
				c.fill ( math::rect ( hx - 2.0f + ( wire_low_nibble ? adv : 0.0f ), y + 2.0f, adv + 4.0f, row_h - 4.0f ), 0.0f, ink ( tone::SELECT_LINE ) );
			else if ( at == hovered )
				c.fill ( math::rect ( hx - 2.0f, y + 1.0f, adv * 2.0f + 4.0f, row_h - 2.0f ), metric::radius, ink ( tone::HOVER ) );

			if ( written )
				c.fill ( math::rect ( hx, y + row_h - 3.0f, adv * 2.0f, 1.0f ), 0.0f, ink ( tone::FUNCTION ) );

			c.text ( pair, render::font::MONO, math::vec2 ( hx, ry ), changed ? ink ( tone::WARNING ) : ink ( tone::BYTES ) );
			c.text ( glyph, render::font::MONO, math::vec2 ( tx, ry ), changed ? ink ( tone::WARNING ) : ink ( tone::INK_SOFT ) );

		}

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "wire_hex_bar" ), list, wire_hex_scroll, static_cast < float > ( rows ) + 1.0f, visible );

	int32_t shown = hovered >= 0 ? hovered : wire_cursor;
	base::writer status;

	if ( shown >= 0 && shown < count ) {

		status.add ( L"offset " ).hex ( static_cast < uint64_t > ( shown ) ).add ( L"  value " ).number ( bytes [ static_cast < size_t > ( shown ) ] );

		if ( shown < item->writers.count ( ) && item->writers [ static_cast < size_t > ( shown ) ] ) {

			status.add ( L"  written by " );
			describe_pointer ( item->writers [ static_cast < size_t > ( shown ) ], status );
			status.add ( L" (double-click to go there)" );

		} else if ( !item->writers.empty ( ) )
			status.add ( L"  no writer seen in the run trace" );

	} else if ( item->writers.empty ( ) && item->outgoing )
		status.add ( L"Run a trace (Debugger, Run trace) before this packet is built to see which instruction wrote each byte." );

	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( footer.x + 12.0f, footer.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, footer.w - 24.0f );

}

void ui::app::draw_wire_stack ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	const wire::packet* item = wire_picked ( );
	math::rect caption ( area.x, area.y, area.w, row_h );
	math::rect list ( area.x, caption.bottom ( ), area.w, area.bottom ( ) - caption.bottom ( ) );

	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Call stack", render::font::SMALL_STRONG, math::vec2 ( area.x + 12.0f, caption.center ( ).y ), ink ( tone::INK_SOFT ) );

	if ( !item )
		return;

	c.text ( L"double-click a frame to open its code", render::font::SMALL, math::vec2 ( area.right ( ) - 14.0f, caption.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, area.w * 0.6f );

	int32_t total = item->depth;
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t clicked = gauge_list ( "wire_stack", list, wire_stack_scroll, total, first, shift, doubled );

	if ( clicked >= 0 ) {

		wire_frame = clicked;

		if ( doubled )
			wire_jump ( item->stack [ clicked ] );

	}

	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	float x_index = list.x + 12.0f;
	float x_symbol = x_index + adv * 4.0f;
	float x_source = x_symbol + list.w * 0.5f;

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		float y = list.y + static_cast < float > ( k ) * row_h - shift;
		float ry = y + row_h * 0.5f;
		base::writer index;
		base::writer symbol;
		base::writer where;
		source_spot spot;

		if ( row == wire_frame )
			c.fill ( math::rect ( list.x, y, list.w, row_h ), 0.0f, ink ( tone::SELECT ) );

		index.number ( row );

		if ( row < item->places.count ( ) && !item->places [ static_cast < size_t > ( row ) ].empty ( ) ) {

			symbol.add ( item->places [ static_cast < size_t > ( row ) ].get ( ) );

			if ( row < item->sources.count ( ) )
				where.add ( item->sources [ static_cast < size_t > ( row ) ].get ( ) );

		} else {

			describe_pointer ( item->stack [ row ], symbol );

			if ( locate_source ( item->stack [ row ] - 1, spot ) && spot.found )
				where.add ( path_leaf ( spot.file.get ( ) ) ).add ( L":" ).number ( spot.line );

		}

		if ( !symbol.size ( ) )
			symbol.add ( L"0x" ).hex ( item->stack [ row ] );

		c.text ( index.text ( ), render::font::MONO, math::vec2 ( x_index, ry ), ink ( tone::INK_FAINT ) );
		c.text ( symbol.text ( ), render::font::MONO, math::vec2 ( x_symbol, ry ), ink ( tone::FUNCTION ), render::align::LEFT, where.size ( ) ? x_source - x_symbol - 12.0f : list.right ( ) - x_symbol - 16.0f );

		if ( where.size ( ) )
			c.text ( where.text ( ), render::font::MONO, math::vec2 ( x_source, ry ), ink ( tone::COMMENT ), render::align::LEFT, list.right ( ) - x_source - 16.0f );

	}

	c.pop_clip ( );

}

void ui::app::draw_wire ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::NETWORK, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Wire", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	base::writer summary;

	summary.number ( wire_session.packets.count ( ) ).add ( wire_session.packets.count ( ) == 1 ? L" packet" : L" packets" );

	if ( wire_on )
		summary.add ( debugger::active ( ) ? L", capturing" : L", capture armed" );

	if ( !wire_schema.files.empty ( ) )
		summary.add ( L", " ).number ( wire_schema.messages.count ( ) ).add ( L" protobuf messages known" );

	float summary_w = c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( area.x + 80.0f, header.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( !wire_status.empty ( ) )
		c.text ( wire_status.get ( ), render::font::SMALL, math::vec2 ( header.right ( ) - 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ).fade ( wire_status.alpha ( base::seconds ( ) ) ), render::align::RIGHT, header.right ( ) - area.x - 80.0f - summary_w - 40.0f );

	float right_w = 0.0f;
	const wchar_t* labels [ 5 ] = { L"Save", wire_comparing ? L"End compare" : L"Compare with saved", L"Export text", L"Export JSON", L"Resend edited" };

	for ( const wchar_t* label : labels )
		right_w += wire_chip_width ( c, label ) + 2.0f;

	float left_w = wire_chip_width ( c, wire_on ? L"Stop capture" : L"Capture" ) + 2.0f + wire_chip_width ( c, L"Clear" ) + 10.0f + 260.0f + 12.0f;
	bool wrapped = left_w + right_w + 20.0f > area.w;
	math::rect bar ( area.x, header.bottom ( ), area.w, metric::field + 8.0f + ( wrapped ? metric::field + 2.0f : 0.0f ) );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	draw_wire_bar ( bar );

	math::rect body ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );
	wire_columns columns;

	measure_wire_columns ( columns );

	float split = math::floor ( base::min ( base::max ( body.w * wire_list_share, columns.total ), body.w * wire_list_most ) );
	math::rect left ( body.x, body.y, split, body.h );
	math::rect right ( body.x + split + 1.0f, body.y, body.w - split - 1.0f, body.h );

	c.fill ( math::rect ( left.right ( ), body.y, 1.0f, body.h ), 0.0f, ink ( tone::LINE ) );
	draw_wire_list ( left );

	float tree_h = math::floor ( right.h * 0.42f );
	float hex_h = math::floor ( right.h * 0.36f );

	draw_wire_tree ( math::rect ( right.x, right.y, right.w, tree_h ) );
	draw_wire_hex ( math::rect ( right.x, right.y + tree_h, right.w, hex_h ) );
	draw_wire_stack ( math::rect ( right.x, right.y + tree_h + hex_h, right.w, right.h - tree_h - hex_h ) );

}