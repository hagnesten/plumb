#include "ui/tools/protocol/actions/actions.h"
#include "wire/capture/store/store.h"
#include "base/strings/strings.h"

void ui::app::protocol_analyze ( bool outgoing ) {

	protocol_outgoing = outgoing;
	protocol_ready = false;
	protocol_pick = -1;
	protocol_found = wire::protocol_report ( );

	uint64_t span = file.loaded ( ) ? file.high ( ) - file.base : 0x200000;

	if ( !wire::analyze_protocol ( wire_session, outgoing, debug_state.image_base, span, protocol_found ) ) {

		tap_note.set ( L"Not enough captured traffic. Capture in Wire first." );

		return;

	}

	wire::protocol_report scratch;

	wire::split_messages ( wire_session, outgoing, scratch, protocol_messages );
	protocol_ready = true;
	protocol_pick = protocol_found.types.empty ( ) ? -1 : 0;
	protocol_sequence = protocol_sequence_start;
	tap_note.set ( base::writer ( ).add ( L"Found " ).number ( protocol_found.types.count ( ) ).add ( protocol_found.types.count ( ) == 1 ? L" message type in " : L" message types in " ).number ( protocol_found.messages ).add ( L" messages." ).text ( ) );

}

void ui::app::protocol_capture ( const wchar_t* path, const wchar_t* target ) {

	wire::capture loaded;
	uint64_t saved_base = 0;

	if ( !wire::load_capture ( path, loaded ) )
		return;

	base::parse_hex ( loaded.name.get ( ), saved_base );

	uint64_t delta = debug_state.image_base - saved_base;

	for ( wire::packet& item : loaded.packets ) {

		for ( int32_t i = 0; i < item.depth; i++ ) {

			if ( saved_base && item.stack [ i ] >= saved_base && item.stack [ i ] < saved_base + 0x200000 )
				item.stack [ i ] += delta;

		}

	}

	wire_session = loaded;
	base::copy_text ( target, protocol_target.text, 256 );
	protocol_target.length = base::text_length ( protocol_target.text );
	protocol_target.caret = protocol_target.length;
	protocol_target.anchor = protocol_target.length;
	protocol_target.revision++;
	show_view ( view::TAP, 0 );
	tap_mode = 5;
	protocol_analyze ( true );

}

void ui::app::protocol_send ( int32_t mode ) {

	if ( !protocol_ready || protocol_pick < 0 || protocol_pick >= protocol_found.types.count ( ) )
		return;

	if ( protocol_job.state == 1 ) {

		tap_note.set ( L"The last message is still in flight." );

		return;

	}

	const wire::message_type& type = protocol_found.types [ static_cast < size_t > ( protocol_pick ) ];
	const wire::message_ref* sample = nullptr;

	for ( const wire::message_ref& item : protocol_messages ) {

		if ( !sample && ( !protocol_found.opcode.found || wire::load_field ( item.bytes.data ( ), item.bytes.count ( ), protocol_found.opcode ) == type.opcode ) )
			sample = &item;

	}

	char host [ 64 ];
	uint16_t port = 0;
	base::list < uint8_t > frame;

	if ( !sample || !wire::parse_target ( protocol_target.text, host, 64, port ) ) {

		tap_note.set ( L"Type the server as host:port, for example 127.0.0.1:47001." );

		return;

	}

	uint64_t opcode = mode == 3 ? protocol_other_opcode : type.opcode;

	if ( !wire::build_message ( protocol_found, opcode, sample->bytes.data ( ), sample->bytes.count ( ), protocol_sequence++, frame ) )
		return;

	int32_t prefix = protocol_found.framed ? ( protocol_found.framing == wire::prefix::U16_BIG || protocol_found.framing == wire::prefix::U16_LITTLE ? 2 : 4 ) : 0;

	if ( mode == 1 && frame.count ( ) > prefix + 6 ) {

		int32_t first = prefix + 6;
		int32_t at = first + protocol_fuzz++ % ( frame.count ( ) - first );

		frame [ static_cast < size_t > ( at ) ] ^= 0x5A;

	} else if ( mode == 2 && protocol_found.framed )
		frame [ 0 ] = static_cast < uint8_t > ( frame [ 0 ] + 16 );

	if ( !wire::start_replay ( protocol_job, host, port, frame.data ( ), frame.count ( ) ) ) {

		tap_note.set ( L"Could not start the connection." );

		return;

	}

	protocol_waiting = true;
	protocol_job.closed = false;

	base::writer line;
	const wchar_t* names [ 4 ] = { L"replay", L"flipped byte", L"bad length", L"other opcode" };

	line.add ( names [ mode & 3 ] ).add ( L" type 0x" ).hex ( opcode ).add ( L" sequence " ).number ( static_cast < int32_t > ( protocol_sequence - 1 ) );
	protocol_log.push ( base::text ( line.text ( ) ) );

}

void ui::app::protocol_tick ( ) {

	if ( !protocol_waiting || protocol_job.state != 2 )
		return;

	protocol_waiting = false;
	protocol_job.state = 0;

	base::writer line;
	int32_t prefix = protocol_found.framed ? ( protocol_found.framing == wire::prefix::U16_BIG || protocol_found.framing == wire::prefix::U16_LITTLE ? 2 : 4 ) : 0;
	int32_t size = protocol_job.reply.count ( );

	line.add ( L"  ->  " );

	if ( !protocol_job.connected )
		line.add ( L"could not connect" );
	else if ( !protocol_job.sent )
		line.add ( L"could not send" );
	else if ( protocol_job.closed || !size )
		line.add ( L"the server closed the connection" );
	else {

		line.number ( size ).add ( L" bytes back" );

		if ( size > prefix && protocol_found.opcode.found )
			line.add ( L", opcode 0x" ).hex ( wire::load_field ( protocol_job.reply.data ( ) + prefix, size - prefix, protocol_found.opcode ) );

	}

	if ( !protocol_log.empty ( ) )
		protocol_log [ static_cast < size_t > ( protocol_log.count ( ) - 1 ) ].append ( line.text ( ) );

	while ( protocol_log.count ( ) > protocol_log_limit )
		protocol_log.remove_at ( 0 );

}

void ui::app::protocol_jump ( ) {

	if ( protocol_pick < 0 || protocol_pick >= protocol_found.types.count ( ) )
		return;

	const wire::message_type& type = protocol_found.types [ static_cast < size_t > ( protocol_pick ) ];

	if ( !type.origins.empty ( ) )
		wire_jump ( type.origins [ 0 ].address );
	else if ( !type.senders.empty ( ) )
		wire_jump ( type.senders [ 0 ].address );

}