#ifdef PLUMB_HARNESS

#include "host/protocol_test/protocol_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/core/log/log.h"
#include "debugger/wire/queue/queue.h"
#include "wire/protocol/protocol.h"
#include "wire/capture/store/store.h"
#include "platform/network/network.h"
#include "platform/clock/clock.h"
#include "base/clock/clock.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "x86/decoder/decoder.h"
#include <windows.h>

void* host::start_server_process ( const wchar_t* program, const wchar_t* arguments ) {

	base::writer line;
	wchar_t text [ 1200 ];
	STARTUPINFOW startup = { };
	PROCESS_INFORMATION made = { };

	line.add ( L"\"" ).add ( program ).add ( L"\" " ).add ( arguments );
	base::copy_text ( line.text ( ), text, 1200 );
	startup.cb = sizeof ( startup );
	startup.dwFlags = STARTF_USESHOWWINDOW;
	startup.wShowWindow = SW_HIDE;

	if ( !CreateProcessW ( nullptr, text, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &made ) )
		return nullptr;

	CloseHandle ( made.hThread );

	return made.hProcess;

}

bool host::protocol_test_mode ( ) {

	const wchar_t* target = argument ( L"--protocol-test" );
	const wchar_t* program = argument ( L"--debug-target" );

	if ( !target || !program )
		return false;

	base::list < char > out;
	base::list < debug_symbol > symbols;
	int32_t failures = 0;

	x86::prepare ( );
	parse_debug_symbols ( argument ( L"--debug-symbols" ), symbols );

	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	uint16_t port = static_cast < uint16_t > ( number_argument ( L"--port", 47310 ) );
	base::writer server_arguments;
	base::writer client_arguments;

	server_arguments.add ( L"--nogfx --cipher none --server --seconds 40 --port " ).number ( port );
	client_arguments.add ( L"--nogfx --cipher none --client --seconds 5 --port " ).number ( port );

	void* server = start_server_process ( program, server_arguments.text ( ) );

	platform::sleep ( 500 );
	debugger::set_wire ( true, nullptr, 0 );

	if ( !server || !entry || !debugger::start ( program, client_arguments.text ( ), L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );
	uint64_t base = now.image_base;

	remote_report ( out, L"client stopped at its entry", now, failures, now.state == debugger::status::PAUSED && base );
	debugger::send ( debugger::order::CONTINUE );

	wire::capture session;
	base::list < wire::packet > batch;
	double started = base::seconds ( );

	while ( base::seconds ( ) - started < 14.0 ) {

		platform::sleep ( 50 );
		debugger::take_packets ( batch );

		for ( wire::packet& item : batch )
			session.packets.push ( item );

		batch.clear ( );

		debugger::snapshot state = debugger::read ( );

		if ( state.state == debugger::status::EXITED || state.state == debugger::status::FAILED )
			break;

	}

	append ( out, base::writer ( ).add ( L"captured " ).number ( session.packets.count ( ) ).add ( L" packets" ) );

	if ( const wchar_t* save = argument ( L"--protocol-save" ) ) {

		session.name.set ( base::writer ( ).hex ( base ).text ( ) );
		wire::save_capture ( session, save );

	}

	wire::protocol_report found;

	bool analysed = wire::analyze_protocol ( session, true, base, 0x200000, found );

	remote_report ( out, L"the capture has enough traffic", now, failures, session.packets.count ( ) >= 12 && analysed );
	remote_report ( out, L"length-prefixed frames are found", now, failures, found.framed && found.framing == wire::prefix::U32_LITTLE );

	append ( out, base::writer ( ).add ( L"length at " ).number ( found.length.offset ).add ( L" size " ).number ( found.length.size ).add ( L" opcode at " ).number ( found.opcode.offset ).add ( L" size " ).number ( found.opcode.size ).add ( L" sequence at " ).number ( found.sequence.offset ).add ( L" size " ).number ( found.sequence.size ) );

	remote_report ( out, L"length, opcode and sequence fields are found", now, failures, found.length.found && found.length.offset == 0 && found.length.size == 2 && found.opcode.found && found.opcode.offset == 2 && found.opcode.size == 1 && found.sequence.found && found.sequence.offset == 3 && found.sequence.size == 2 );

	bool op2 = false;
	bool op3 = false;
	bool op4 = false;
	bool mapped = true;

	for ( const wire::message_type& type : found.types ) {

		base::writer line;
		const wchar_t* sender = type.senders.empty ( ) ? L"?" : frame_owner ( symbols, base, type.senders [ 0 ].address );
		const wchar_t* origin = type.origins.empty ( ) ? L"?" : frame_owner ( symbols, base, type.origins [ 0 ].address );

		line.add ( L"type " ).number ( static_cast < int32_t > ( type.opcode ) ).add ( L": " ).number ( type.count ).add ( L" messages, " ).number ( type.min_size ).add ( L"-" ).number ( type.max_size ).add ( L" bytes, sent by " ).add ( sender ).add ( L" from " ).add ( origin ).add ( L" at 0x" ).hex ( type.origins.empty ( ) ? 0 : type.origins [ 0 ].address - base );
		append ( out, line );

		mapped = mapped && base::same_text ( sender, L"send_packet" ) && base::same_text ( origin, L"client_thread" ) && type.origins.count ( ) == 1;
		op2 = op2 || ( type.opcode == 2 && type.count >= 2 && type.min_size == 17 );
		op3 = op3 || ( type.opcode == 3 && type.count >= 1 );
		op4 = op4 || ( type.opcode == 4 && type.count >= 1 );

	}

	bool distinct = true;

	for ( int32_t a = 0; a < found.types.count ( ); a++ ) {

		for ( int32_t b = a + 1; b < found.types.count ( ); b++ )
			distinct = distinct && !found.types [ static_cast < size_t > ( a ) ].origins.empty ( ) && !found.types [ static_cast < size_t > ( b ) ].origins.empty ( ) && found.types [ static_cast < size_t > ( a ) ].origins [ 0 ].address != found.types [ static_cast < size_t > ( b ) ].origins [ 0 ].address;

	}

	remote_report ( out, L"packets are grouped by opcode", now, failures, op2 && op3 && op4 );
	remote_report ( out, L"each type maps to its own call site in client_thread", now, failures, mapped && distinct );

	wire::protocol_report scratch;
	base::list < wire::message_ref > messages;

	wire::split_messages ( session, true, scratch, messages );

	const wire::message_ref* position = nullptr;

	for ( const wire::message_ref& item : messages ) {

		if ( !position && wire::load_field ( item.bytes.data ( ), item.bytes.count ( ), found.opcode ) == 2 )
			position = &item;

	}

	base::list < uint8_t > frame;
	uint8_t reply [ 64 ] = { };
	bool replayed = false;
	bool answered = false;
	bool mutated = false;
	bool closed = false;

	if ( position && wire::build_message ( found, 2, position->bytes.data ( ), position->bytes.count ( ), 5000, frame ) ) {

		int64_t link = platform::tcp_connect ( "127.0.0.1", port, 2000 );

		replayed = link != platform::no_socket && platform::tcp_send ( link, frame.data ( ), frame.count ( ) );

		int32_t got = replayed ? platform::tcp_receive ( link, reply, 64, 2000 ) : 0;

		answered = got >= 9 && reply [ 4 + 2 ] == 0x82;
		append ( out, base::writer ( ).add ( L"replayed type 2 with sequence 5000, got " ).number ( got ).add ( L" bytes, reply opcode 0x" ).hex ( got >= 7 ? reply [ 6 ] : 0 ) );

		wire::build_message ( found, 0x55, position->bytes.data ( ), position->bytes.count ( ), 5001, frame );
		platform::tcp_send ( link, frame.data ( ), frame.count ( ) );
		got = platform::tcp_receive ( link, reply, 64, 2000 );
		mutated = got >= 9 && reply [ 6 ] == 0xD5;
		append ( out, base::writer ( ).add ( L"mutated opcode to 0x55, got " ).number ( got ).add ( L" bytes, reply opcode 0x" ).hex ( got >= 7 ? reply [ 6 ] : 0 ) );

		uint8_t broken [ 8 ] = { 0xFF, 0xFF, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04 };

		platform::tcp_send ( link, broken, 8 );
		got = platform::tcp_receive ( link, reply, 64, 1500 );
		closed = got <= 0;
		append ( out, base::writer ( ).add ( L"sent a frame with a wrong length, got " ).number ( got ).add ( L" bytes back" ) );
		platform::tcp_close ( link );

	}

	remote_report ( out, L"a replayed message is answered by the server", now, failures, replayed && answered );
	remote_report ( out, L"a mutated opcode is accepted and answered with its own opcode", now, failures, mutated );
	remote_report ( out, L"a mutated length makes the server drop the connection", now, failures, closed );

	debugger::send ( debugger::order::STOP );
	remote_settle ( 0, 3000 );

	if ( server ) {

		TerminateProcess ( static_cast < HANDLE > ( server ), 0 );
		CloseHandle ( static_cast < HANDLE > ( server ) );

	}

	append ( out, base::writer ( ).add ( L"failures " ).number ( failures ) );
	write_text ( target, out );

	return true;

}

#endif