#include "debugger/remote/target/target.h"
#include "debugger/remote/session/session.h"
#include "debugger/target/slots/slots.h"
#include "base/strings/strings.h"

void debugger::remote::terminate ( base::list < char >& text ) {

	text.push ( 0 );

}

bool debugger::remote::exchange ( const base::list < char >& body, base::list < char >& reply, int32_t timeout_ms ) {

	__atomic_add_fetch ( &state.wanting, 1, __ATOMIC_SEQ_CST );
	state.wire.enter ( );
	__atomic_sub_fetch ( &state.wanting, 1, __ATOMIC_SEQ_CST );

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

int32_t debugger::remote::pc_slot ( ) {

	return set_program_slot ( state.set, state.wide );

}

uint64_t debugger::remote::read_value ( const uint8_t* bytes, int32_t size, bool big ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < size && i < 8; i++ ) {

		int32_t at = big ? i : size - 1 - i;

		value = ( value << 8 ) | bytes [ at ];

	}

	return value;

}

bool debugger::remote::read_layout ( const uint8_t* bytes, int32_t made, uint64_t* values ) {

	bool any = false;

	for ( const remote_register& item : state.layout ) {

		int32_t size = item.bits / 8;

		if ( item.slot < 0 || item.slot >= register_room || size <= 0 || size > 8 || item.offset + size > made )
			continue;

		values [ item.slot ] = read_value ( bytes + item.offset, size, state.big );
		any = true;

	}

	return any;

}

bool debugger::remote::read_registers ( uint64_t* values ) {

	base::list < char > reply;

	for ( int32_t i = 0; i < register_room; i++ )
		values [ i ] = 0;

	if ( !exchange ( "g", reply ) || reply_error ( reply ) )
		return false;

	uint8_t bytes [ 4096 ];
	int32_t made = decode_hex_bytes ( reply.data ( ), reply.count ( ), bytes, sizeof ( bytes ) );

	if ( !state.layout.empty ( ) )
		return read_layout ( bytes, made, values );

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

bool debugger::remote::register_place ( int32_t slot, int32_t& number, int32_t& size, int32_t& offset ) {

	number = -1;

	if ( !state.layout.empty ( ) ) {

		for ( const remote_register& item : state.layout ) {

			if ( item.slot == slot && item.bits >= 8 && item.bits <= 64 ) {

				number = item.number;
				size = item.bits / 8;
				offset = item.offset;

			}

		}

		return number >= 0;

	}

	int32_t count = state.wide ? 18 : 10;

	for ( int32_t r = 0; r < count; r++ ) {

		if ( gpr_slot ( r, state.wide ) != slot )
			continue;

		number = r;
		size = state.wide && r < 17 ? 8 : 4;
		offset = state.wide ? r * 8 : r * 4;

	}

	return number >= 0;

}

bool debugger::remote::write_register ( int32_t slot, uint64_t value ) {

	int32_t number = -1;
	int32_t size = 0;
	int32_t offset = 0;

	if ( !state.paused || !state.link.connected ( ) || slot < 0 || slot >= register_room || !register_place ( slot, number, size, offset ) )
		return false;

	uint8_t bytes [ 8 ] = { };

	for ( int32_t i = 0; i < size; i++ )
		bytes [ state.big ? size - 1 - i : i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

	base::list < char > body;
	base::list < char > reply;

	add_text ( body, "P" );
	add_hex ( body, static_cast < uint64_t > ( number ) );
	body.push ( '=' );
	add_bytes_hex ( body, bytes, size );

	bool written = exchange ( body, reply ) && reply_ok ( reply );

	if ( !written && reply.empty ( ) ) {

		base::list < char > all;

		if ( !exchange ( "g", all ) || reply_error ( all ) )
			return false;

		uint8_t raw [ 4096 ];
		int32_t made = decode_hex_bytes ( all.data ( ), all.count ( ), raw, sizeof ( raw ) );

		if ( offset + size > made )
			return false;

		for ( int32_t i = 0; i < size; i++ )
			raw [ offset + i ] = bytes [ i ];

		body.clear ( );
		add_text ( body, "G" );
		add_bytes_hex ( body, raw, made );
		written = exchange ( body, reply ) && reply_ok ( reply );

	}

	if ( !written )
		return false;

	state.guard.enter ( );
	state.published.registers [ slot ] = value;

	if ( slot == pc_slot ( ) )
		state.published.pc = value;

	state.published.serial++;
	state.guard.leave ( );

	return true;

}

void debugger::remote::publish ( status value, const wchar_t* note ) {

	uint64_t registers [ register_room ] = { };
	uint64_t stack [ 64 ] = { };
	int32_t stack_count = 0;
	bool have = value == status::PAUSED && read_registers ( registers );

	if ( have ) {

		int32_t width = state.wide ? 8 : 4;
		uint8_t raw [ 512 ];

		if ( read_raw ( registers [ set_stack_slot ( state.set, state.wide ) ], raw, static_cast < size_t > ( 64 * width ) ) ) {

			for ( int32_t i = 0; i < 64; i++ )
				stack [ i ] = read_value ( raw + i * width, width, state.big );

			stack_count = 64;

		}

	}

	state.guard.enter ( );

	snapshot& out = state.published;

	out.state = value;
	out.image_base = state.image_base;
	out.wide = state.wide;
	out.set = state.set;
	out.attached = true;
	out.process_id = state.process_id;
	out.thread_id = state.thread_id;
	out.serial++;

	if ( have ) {

		for ( int32_t i = 0; i < register_room; i++ )
			out.registers [ i ] = registers [ i ];

		out.pc = registers [ pc_slot ( ) ];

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