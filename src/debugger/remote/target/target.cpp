#include "debugger/remote/target/target.h"
#include "debugger/remote/session/session.h"
#include "debugger/target/slots/slots.h"
#include "base/strings/strings.h"

void debugger::remote::terminate ( base::list < char >& text ) {

	text.push ( 0 );

}

bool debugger::remote::exchange ( const base::list < char >& body, base::list < char >& reply, int32_t timeout_ms ) {

	state.wire.enter ( );

	bool ok = state.link.send ( body.data ( ), body.count ( ) ) && state.link.receive ( reply, timeout_ms );

	state.wire.leave ( );

	return ok;

}

bool debugger::remote::exchange ( const char* body, base::list < char >& reply, int32_t timeout_ms ) {

	base::list < char > text;

	add_text ( text, body );

	return exchange ( text, reply, timeout_ms );

}

bool debugger::remote::reply_ok ( const base::list < char >& reply ) {

	return reply.count ( ) == 2 && reply [ 0 ] == 'O' && reply [ 1 ] == 'K';

}

bool debugger::remote::reply_error ( const base::list < char >& reply ) {

	return reply.empty ( ) || ( reply [ 0 ] == 'E' && reply.count ( ) == 3 );

}

bool debugger::remote::read_raw ( uint64_t address, uint8_t* out, size_t size ) {

	int32_t chunk = state.link.packet_size / 2 - 32;

	if ( chunk < 64 )
		chunk = 64;

	if ( chunk > 2048 )
		chunk = 2048;

	size_t done = 0;
	base::list < char > body;
	base::list < char > reply;

	while ( done < size ) {

		int32_t piece = static_cast < int32_t > ( size - done < static_cast < size_t > ( chunk ) ? size - done : static_cast < size_t > ( chunk ) );

		body.clear ( );
		add_text ( body, "m" );
		add_hex ( body, address + done );
		body.push ( ',' );
		add_hex ( body, static_cast < uint64_t > ( piece ) );

		if ( !exchange ( body, reply ) || reply_error ( reply ) )
			return false;

		int32_t made = decode_hex_bytes ( reply.data ( ), reply.count ( ), out + done, piece );

		if ( made <= 0 )
			return false;

		done += static_cast < size_t > ( made );

		if ( made < piece )
			return false;

	}

	return true;

}

bool debugger::remote::write_raw ( uint64_t address, const uint8_t* data, size_t size ) {

	size_t done = 0;
	base::list < char > body;
	base::list < char > reply;

	while ( done < size ) {

		int32_t piece = static_cast < int32_t > ( size - done < 1024 ? size - done : 1024 );

		body.clear ( );
		add_text ( body, "M" );
		add_hex ( body, address + done );
		body.push ( ',' );
		add_hex ( body, static_cast < uint64_t > ( piece ) );
		body.push ( ':' );
		add_bytes_hex ( body, data + done, piece );

		if ( !exchange ( body, reply ) || !reply_ok ( reply ) )
			return false;

		done += static_cast < size_t > ( piece );

	}

	return true;

}

void debugger::remote::forget_pages ( ) {

	state.guard.enter ( );

	for ( cached_page& page : state.pages )
		page.valid = false;

	state.guard.leave ( );

}

int32_t debugger::remote::gpr_slot ( int32_t gdb, bool wide ) {

	if ( gdb < 0 || gdb >= ( wide ? 18 : 10 ) )
		return -1;

	return register_slot ( wide ? gdb_names64 [ gdb ] : gdb_names32 [ gdb ], wide );

}

bool debugger::remote::read_registers ( uint64_t* values ) {

	base::list < char > reply;

	for ( int32_t i = 0; i < 18; i++ )
		values [ i ] = 0;

	if ( !exchange ( "g", reply ) || reply_error ( reply ) )
		return false;

	uint8_t bytes [ 1024 ];
	int32_t made = decode_hex_bytes ( reply.data ( ), reply.count ( ), bytes, sizeof ( bytes ) );

	if ( state.wide ) {

		if ( made < 17 * 8 + 4 )
			return false;

		for ( int32_t r = 0; r < 17; r++ ) {

			uint64_t value = 0;

			for ( int32_t b = 7; b >= 0; b-- )
				value = ( value << 8 ) | bytes [ r * 8 + b ];

			int32_t slot = gpr_slot ( r, true );

			if ( slot >= 0 )
				values [ slot ] = value;

		}

		int32_t flags = gpr_slot ( 17, true );

		if ( flags >= 0 )
			values [ flags ] = static_cast < uint64_t > ( bytes [ 136 ] ) | ( static_cast < uint64_t > ( bytes [ 137 ] ) << 8 ) | ( static_cast < uint64_t > ( bytes [ 138 ] ) << 16 ) | ( static_cast < uint64_t > ( bytes [ 139 ] ) << 24 );

		return true;

	}

	if ( made < 40 )
		return false;

	for ( int32_t r = 0; r < 10; r++ ) {

		uint64_t value = static_cast < uint64_t > ( bytes [ r * 4 ] ) | ( static_cast < uint64_t > ( bytes [ r * 4 + 1 ] ) << 8 ) | ( static_cast < uint64_t > ( bytes [ r * 4 + 2 ] ) << 16 ) | ( static_cast < uint64_t > ( bytes [ r * 4 + 3 ] ) << 24 );

		int32_t slot = gpr_slot ( r, false );

		if ( slot >= 0 )
			values [ slot ] = value;

	}

	return true;

}

void debugger::remote::publish ( status value, const wchar_t* note ) {

	uint64_t registers [ 18 ] = { };
	uint64_t stack [ 64 ] = { };
	int32_t stack_count = 0;
	bool have = value == status::PAUSED && read_registers ( registers );

	if ( have ) {

		int32_t width = state.wide ? 8 : 4;
		uint8_t raw [ 512 ];

		if ( read_raw ( registers [ stack_slot ( state.wide ) ], raw, static_cast < size_t > ( 64 * width ) ) ) {

			for ( int32_t i = 0; i < 64; i++ ) {

				uint64_t item = 0;

				for ( int32_t b = width - 1; b >= 0; b-- )
					item = ( item << 8 ) | raw [ i * width + b ];

				stack [ i ] = item;

			}

			stack_count = 64;

		}

	}

	state.guard.enter ( );

	snapshot& out = state.published;

	out.state = value;
	out.image_base = state.image_base;
	out.wide = state.wide;
	out.attached = true;
	out.process_id = state.process_id;
	out.thread_id = state.thread_id;
	out.serial++;

	if ( have ) {

		for ( int32_t i = 0; i < 18; i++ )
			out.registers [ i ] = registers [ i ];

		out.pc = registers [ 16 ];

		for ( int32_t i = 0; i < 64; i++ )
			out.stack [ i ] = stack [ i ];

		out.stack_count = stack_count;

	}

	base::copy_text ( note ? note : L"", out.note, 200 );
	state.stop_serial++;
	state.guard.leave ( );
	state.paused = value == status::PAUSED;

}

void debugger::remote::finish ( const wchar_t* note, uint32_t code ) {

	state.alive = false;
	state.paused = false;

	state.guard.enter ( );
	state.published.state = status::EXITED;
	state.published.exit_code = code;
	state.published.serial++;
	base::copy_text ( note, state.published.note, 200 );
	state.guard.leave ( );

	log_line ( note );
	state.link.close ( );

}

void debugger::remote::fail ( const wchar_t* note ) {

	state.alive = false;
	state.paused = false;

	state.guard.enter ( );
	state.published.state = status::FAILED;
	state.published.serial++;
	base::copy_text ( note, state.published.note, 200 );
	state.guard.leave ( );

	log_line ( note );
	state.link.close ( );

}
