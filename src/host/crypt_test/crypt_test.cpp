#ifdef PLUMB_HARNESS

#include "host/crypt_test/crypt_test.h"
#include "host/protocol_test/protocol_test.h"
#include "host/debug_test/debug_test.h"
#include "host/remote_test/remote_test.h"
#include "host/headless/capture.h"
#include "debugger/core/log/log.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/target/images/images.h"
#include "wire/protocol/protocol.h"
#include "wire/capture/store/store.h"
#include "platform/clock/clock.h"
#include "base/clock/clock.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "x86/decoder/decoder.h"
#include <windows.h>

void host::fresh_key ( uint8_t* out, int32_t size, int32_t salt ) {

	LARGE_INTEGER counter;
	uint64_t state;

	QueryPerformanceCounter ( &counter );
	state = static_cast < uint64_t > ( counter.QuadPart ) ^ ( static_cast < uint64_t > ( GetCurrentProcessId ( ) ) << 32 ) ^ ( static_cast < uint64_t > ( GetTickCount ( ) ) * 0x9E3779B97F4A7C15ull ) ^ static_cast < uint64_t > ( salt );

	for ( int32_t i = 0; i < size; i++ ) {

		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		out [ i ] = static_cast < uint8_t > ( ( state >> 24 ) & 0xFF );

	}

}

void host::direction_pass ( bool outgoing, const wire::capture& session, wire::decryptor& state, const base::list < wire::message_ref >& frames, base::writer& line ) {

	wire::refresh_decryptor ( state, frames );
	line.add ( outgoing ? L"out " : L"in " ).number ( frames.count ( ) ).add ( L" frames, " ).number ( wire::covered_end ( state ) + 1 ).add ( L" covered, " ).number ( state.keys.count ( ) ).add ( L" keys" );

}

bool host::crypt_test_mode ( ) {

	const wchar_t* target = argument ( L"--crypt-test" );
	const wchar_t* program = argument ( L"--debug-target" );
	const wchar_t* cipher = argument ( L"--cipher" );

	if ( !target || !program || !cipher )
		return false;

	base::list < char > out;
	int32_t failures = 0;
	uint64_t entry = number_argument ( L"--debug-entry", 0 );
	uint16_t port = static_cast < uint16_t > ( number_argument ( L"--port", 47320 ) );
	uint64_t rotate = number_argument ( L"--rotate", 0 );
	uint64_t salt = number_argument ( L"--salt", 0 );

	x86::prepare ( );

	wire::cipher_kind expected = base::same_text ( cipher, L"aes-gcm" ) ? wire::cipher_kind::AES_GCM : ( base::same_text ( cipher, L"aes-cbc" ) ? wire::cipher_kind::AES_CBC : ( base::same_text ( cipher, L"chacha" ) ? wire::cipher_kind::CHACHA_POLY : ( base::same_text ( cipher, L"rc4" ) ? wire::cipher_kind::RC4 : wire::cipher_kind::XOR_ROLLING ) ) );
	int32_t expected_length = expected == wire::cipher_kind::AES_GCM || expected == wire::cipher_kind::CHACHA_POLY ? 32 : ( expected == wire::cipher_kind::XOR_ROLLING ? 8 : 16 );
	uint8_t key [ 32 ];
	wchar_t key_path [ 300 ];

	fresh_key ( key, 32, static_cast < int32_t > ( salt ) );
	GetTempPathW ( 300, key_path );
	base::copy_text ( base::writer ( ).add ( key_path ).add ( L"plumb-crypt-" ).number ( static_cast < int32_t > ( port ) ).add ( L".key" ).text ( ), key_path, 300 );
	files::write ( key_path, reinterpret_cast < const char* > ( key ), 32 );

	base::writer server_arguments;
	base::writer client_arguments;

	server_arguments.add ( L"--nogfx --server --cipher " ).add ( cipher ).add ( L" --keyfile \"" ).add ( key_path ).add ( L"\" --seconds 40 --port " ).number ( port );
	client_arguments.add ( L"--nogfx --client --cipher " ).add ( cipher ).add ( L" --keyfile \"" ).add ( key_path ).add ( L"\" --seconds 9 --port " ).number ( port );

	if ( rotate ) {

		server_arguments.add ( L" --rotate " ).number ( static_cast < int32_t > ( rotate ) );
		client_arguments.add ( L" --rotate " ).number ( static_cast < int32_t > ( rotate ) );

	}

	void* server = start_server_process ( program, server_arguments.text ( ) );

	platform::sleep ( 500 );
	debugger::set_wire ( true, nullptr, 0 );

	if ( !server || !entry || !debugger::start ( program, client_arguments.text ( ), L"", entry, true ) ) {

		append ( out, base::writer ( ).add ( L"FAIL launch" ) );
		write_text ( target, out );

		return true;

	}

	debugger::snapshot now = remote_settle ( 0, 8000 );

	remote_report ( out, L"client stopped at its entry", now, failures, now.state == debugger::status::PAUSED );
	debugger::send ( debugger::order::CONTINUE );

	wire::capture session;
	wire::decryptor states [ 2 ];
	base::list < wire::packet > batch;
	double started = base::seconds ( );
	double next_look = 2.0;
	int32_t pauses = 0;
	int32_t first_frames [ 2 ] = { -1, -1 };

	while ( base::seconds ( ) - started < 20.0 ) {

		platform::sleep ( 40 );
		debugger::take_packets ( batch );

		for ( wire::packet& item : batch )
			session.packets.push ( item );

		batch.clear ( );

		debugger::snapshot state = debugger::read ( );

		if ( state.state == debugger::status::EXITED || state.state == debugger::status::FAILED )
			break;

		if ( base::seconds ( ) - started < next_look )
			continue;

		next_look += 1.5;

		base::list < wire::message_ref > frames [ 2 ];
		bool wanted = false;

		for ( int32_t d = 0; d < 2; d++ ) {

			wire::protocol_report scratch;

			wire::split_messages ( session, d == 0, scratch, frames [ d ] );
			wire::refresh_decryptor ( states [ d ], frames [ d ] );
			wanted = wanted || ( frames [ d ].count ( ) >= 4 && ( states [ d ].keys.empty ( ) || wire::needs_rescan ( states [ d ], frames [ d ] ) ) );

		}

		if ( !wanted )
			continue;

		uint32_t serial = state.serial;

		debugger::send ( debugger::order::PAUSE );

		debugger::snapshot paused = remote_settle ( serial, 4000 );

		if ( paused.state != debugger::status::PAUSED )
			continue;

		debugger::take_packets ( batch );

		for ( wire::packet& item : batch )
			session.packets.push ( item );

		batch.clear ( );

		base::list < wire::memory_block > image;

		debugger::read_image ( image );
		pauses++;

		for ( int32_t d = 0; d < 2; d++ ) {

			wire::protocol_report scratch;
			base::list < wire::cipher_key > found;
			int32_t from = wire::covered_end ( states [ d ] ) + 1;

			wire::split_messages ( session, d == 0, scratch, frames [ d ] );

			if ( frames [ d ].count ( ) - from < 3 )
				continue;

			wire::recover_keys ( frames [ d ], from, image, found );

			if ( !found.empty ( ) ) {

				if ( first_frames [ d ] < 0 )
					first_frames [ d ] = frames [ d ].count ( );

				wire::add_recovered ( states [ d ], found, frames [ d ].count ( ) );

			}

			wire::refresh_decryptor ( states [ d ], frames [ d ] );

		}

		debugger::send ( debugger::order::CONTINUE );

	}

	debugger::take_packets ( batch );

	for ( wire::packet& item : batch )
		session.packets.push ( item );

	append ( out, base::writer ( ).add ( L"captured " ).number ( session.packets.count ( ) ).add ( L" packets, " ).number ( pauses ).add ( L" pauses to read memory, cipher " ).add ( wire::cipher_name ( expected ) ).add ( L", rotate " ).number ( static_cast < int32_t > ( rotate ) ) );

	for ( int32_t d = 0; d < 2; d++ ) {

		base::list < wire::message_ref > frames;
		wire::protocol_report scratch;
		base::writer line;

		wire::split_messages ( session, d == 0, scratch, frames );
		direction_pass ( d == 0, session, states [ d ], frames, line );
		append ( out, line );

		base::list < base::list < uint8_t > > plain;
		base::list < int32_t > covered;

		int32_t done = wire::decrypt_all ( states [ d ].keys, frames, plain, covered );
		int32_t valid = 0;
		int32_t after_first = 0;
		int32_t valid_after = 0;
		bool key_matches = false;
		wire::capture clear_capture;

		for ( const wire::cipher_key& item : states [ d ].keys ) {

			key_matches = key_matches || ( item.kind == expected && item.length == expected_length && item.generation < 0 );

			for ( int32_t i = 0; i < expected_length && key_matches && rotate == 0; i++ )
				key_matches = key_matches && item.bytes [ i ] == key [ i ];

		}

		for ( int32_t i = 0; i < frames.count ( ); i++ ) {

			bool good = covered [ static_cast < size_t > ( i ) ] >= 0 && wire::structured_plaintext ( plain [ static_cast < size_t > ( i ) ].data ( ), plain [ static_cast < size_t > ( i ) ].count ( ) ) && plain [ static_cast < size_t > ( i ) ].count ( ) >= 5 && plain [ static_cast < size_t > ( i ) ] [ 2 ] < 0xA0;

			valid += good ? 1 : 0;

			if ( first_frames [ d ] >= 0 && i >= first_frames [ d ] ) {

				after_first++;
				valid_after += good ? 1 : 0;

			}

			if ( good ) {

				wire::packet& item = clear_capture.packets.emplace ( );
				int32_t size = plain [ static_cast < size_t > ( i ) ].count ( );

				item.outgoing = true;
				item.socket = 1;
				item.bytes.push ( static_cast < uint8_t > ( size ) );
				item.bytes.push ( 0 );
				item.bytes.push ( 0 );
				item.bytes.push ( 0 );

				for ( uint8_t b : plain [ static_cast < size_t > ( i ) ] )
					item.bytes.push ( b );

			}

		}

		wire::protocol_report fields;
		bool analysed = wire::analyze_protocol ( clear_capture, true, 0, 0, fields );

		append ( out, base::writer ( ).add ( d == 0 ? L"out: " : L"in: " ).number ( done ).add ( L" decrypted, " ).number ( valid ).add ( L" valid messages, " ).number ( valid_after ).add ( L" of " ).number ( after_first ).add ( L" after the first recovery" ) );

		const wchar_t* side = d == 0 ? L"sent" : L"received";

		remote_report ( out, base::writer ( ).add ( L"a key was recovered for the " ).add ( side ).add ( L" stream" ).text ( ), now, failures, !states [ d ].keys.empty ( ) && states [ d ].keys [ 0 ].kind == expected );

		if ( rotate == 0 )
			remote_report ( out, base::writer ( ).add ( L"the recovered " ).add ( side ).add ( L" key equals the key file" ).text ( ), now, failures, key_matches );

		remote_report ( out, base::writer ( ).add ( L"messages sent after the recovery are decrypted without pausing again (" ).add ( side ).add ( L")" ).text ( ), now, failures, after_first >= 3 && valid_after * 100 >= after_first * ( rotate ? 60 : 98 ) );
		remote_report ( out, base::writer ( ).add ( L"the decrypted " ).add ( side ).add ( L" stream shows length, opcode and sequence fields" ).text ( ), now, failures, analysed && fields.length.found && fields.length.offset == 0 && fields.opcode.found && fields.opcode.offset == 2 && fields.sequence.found && fields.sequence.offset == 3 );

	}

	if ( const wchar_t* prefix = argument ( L"--crypt-save" ) ) {

		base::list < char > keys_out;
		wchar_t path [ 400 ];

		base::copy_text ( base::writer ( ).add ( prefix ).add ( L".cap" ).text ( ), path, 400 );
		wire::save_capture ( session, path );

		for ( int32_t d = 0; d < 2; d++ ) {

			base::writer head;

			head.add ( L"side " ).number ( d );
			append ( keys_out, head );

			for ( const wire::cipher_key& item : states [ d ].keys ) {

				base::writer line;

				wire::format_key ( item, line );
				append ( keys_out, line );

			}

		}

		base::copy_text ( base::writer ( ).add ( prefix ).add ( L".keys" ).text ( ), path, 400 );
		files::write ( path, keys_out.data ( ), keys_out.count ( ) );

	}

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