#include "debugger/remote/maps/maps.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/stops/stops.h"

bool debugger::remote::read_text_file ( const char* path, base::list < char >& out ) {

	base::list < char > body;
	base::list < char > reply;
	int32_t length = 0;

	while ( path [ length ] )
		length++;

	out.clear ( );
	add_text ( body, "vFile:open:" );
	add_bytes_hex ( body, path, length );
	add_text ( body, ",0,0" );

	if ( !exchange ( body, reply ) || reply.count ( ) < 2 || reply [ 0 ] != 'F' || reply [ 1 ] == '-' )
		return false;

	int32_t at = 1;
	uint64_t handle = field_hex ( reply, at );
	uint64_t offset = 0;

	for ( int32_t rounds = 0; rounds < 4096; rounds++ ) {

		body.clear ( );
		add_text ( body, "vFile:pread:" );
		add_hex ( body, handle );
		body.push ( ',' );
		add_hex ( body, 2048 );
		body.push ( ',' );
		add_hex ( body, offset );

		if ( !exchange ( body, reply ) || reply.count ( ) < 2 || reply [ 0 ] != 'F' || reply [ 1 ] == '-' )
			break;

		at = 1;

		uint64_t got = field_hex ( reply, at );

		if ( !got )
			break;

		if ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] == ';' )
			at++;

		for ( int32_t i = at; i < reply.count ( ); i++ )
			out.push ( reply [ static_cast < size_t > ( i ) ] );

		offset += got;

		if ( out.count ( ) > ( 1 << 22 ) )
			break;

	}

	body.clear ( );
	add_text ( body, "vFile:close:" );
	add_hex ( body, handle );
	exchange ( body, reply );
	terminate ( out );

	return out.count ( ) > 1;

}

uint64_t debugger::remote::maps_hex ( const char*& at ) {

	uint64_t value = 0;

	while ( hex_digit ( *at ) >= 0 )
		value = ( value << 4 ) | static_cast < uint64_t > ( hex_digit ( *at++ ) );

	return value;

}

bool debugger::remote::parse_maps_line ( const char*& at, maps_line& line ) {

	line = maps_line ( );

	if ( !*at )
		return false;

	line.start = maps_hex ( at );

	if ( *at == '-' )
		at++;

	line.end = maps_hex ( at );

	while ( *at == ' ' )
		at++;

	line.readable = at [ 0 ] == 'r';
	line.writable = at [ 0 ] && at [ 1 ] == 'w';
	line.executable = at [ 0 ] && at [ 1 ] && at [ 2 ] == 'x';

	for ( int32_t field = 0; field < 4 && *at && *at != '\n'; field++ ) {

		while ( *at && *at != ' ' && *at != '\n' )
			at++;

		while ( *at == ' ' )
			at++;

	}

	int32_t k = 0;

	while ( *at && *at != '\n' ) {

		if ( k < 299 )
			line.path [ k++ ] = *at;

		at++;

	}

	line.path [ k ] = 0;

	if ( *at == '\n' )
		at++;

	return true;

}

bool debugger::remote::same_leaf ( const char* path, const wchar_t* module ) {

	const char* leaf = path;

	for ( const char* p = path; *p; p++ ) {

		if ( *p == '/' )
			leaf = p + 1;

	}

	int32_t i = 0;

	for ( ; leaf [ i ] && module [ i ]; i++ ) {

		if ( static_cast < wchar_t > ( static_cast < uint8_t > ( leaf [ i ] ) ) != module [ i ] )
			return false;

	}

	return !leaf [ i ] && !module [ i ];

}

bool debugger::remote::same_bytes ( const char* a, const char* b ) {

	while ( *a && *a == *b )
		a++, b++;

	return *a == *b;

}

bool debugger::remote::contains_bytes ( const char* text, const char* needle ) {

	for ( const char* at = text; *at; at++ ) {

		if ( begins_bytes ( at, needle ) )
			return true;

	}

	return false;

}

bool debugger::remote::begins_bytes ( const char* text, const char* prefix ) {

	int32_t k = 0;

	while ( prefix [ k ] && text [ k ] == prefix [ k ] )
		k++;

	return !prefix [ k ];

}

void debugger::remote::refresh_maps ( ) {

	if ( !state.process_id )
		return;

	char path [ 64 ];
	base::list < char > text;
	const char* head = "/proc/";
	int32_t k = 0;

	for ( ; head [ k ]; k++ )
		path [ k ] = head [ k ];

	char digits [ 16 ];
	int32_t count = 0;
	uint32_t id = state.process_id;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + id % 10 );
		id /= 10;

	} while ( id );

	while ( count )
		path [ k++ ] = digits [ --count ];

	const char* tail = "/maps";

	for ( int32_t t = 0; tail [ t ]; t++ )
		path [ k++ ] = tail [ t ];

	path [ k ] = 0;

	if ( !read_text_file ( path, text ) )
		return;

	base::list < memory_region > mapped;
	base::list < module_info > loaded;
	uint64_t base = 0;
	const char* at = text.data ( );
	maps_line line;

	while ( parse_maps_line ( at, line ) ) {

		if ( !line.readable || line.end <= line.start )
			continue;

		memory_region& region = mapped.emplace ( );

		region.base = line.start;
		region.size = line.end - line.start;
		region.writable = line.writable;
		region.executable = line.executable;
		region.image = line.path [ 0 ] == '/';

		if ( line.path [ 0 ] != '/' )
			continue;

		bool main = state.module [ 0 ] ? same_leaf ( line.path, state.module ) : ( state.executable [ 0 ] && same_bytes ( line.path, state.executable ) );

		if ( main && ( !base || line.start < base ) )
			base = line.start;

		module_info* owner = nullptr;

		for ( module_info& item : loaded ) {

			bool match = true;
			int32_t i = 0;

			for ( ; line.path [ i ] && match; i++ )
				match = item.path [ i ] == static_cast < wchar_t > ( static_cast < uint8_t > ( line.path [ i ] ) );

			if ( match && !item.path [ i ] )
				owner = &item;

		}

		if ( !owner ) {

			owner = &loaded.emplace ( );
			owner->base = line.start;

			int32_t i = 0;

			for ( ; line.path [ i ] && i < 299; i++ )
				owner->path [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( line.path [ i ] ) );

			owner->path [ i ] = 0;

		}

		if ( line.start < owner->base ) {

			owner->size += owner->base - line.start;
			owner->base = line.start;

		}

		if ( line.end > owner->base + owner->size )
			owner->size = line.end - owner->base;

	}

	state.guard.enter ( );
	state.mapped = base::move ( mapped );
	state.loaded = base::move ( loaded );

	if ( base )
		state.image_base = base;

	state.guard.leave ( );

}

uint64_t debugger::remote::base_from_auxv ( ) {

	base::list < char > reply;

	if ( !exchange ( "qXfer:auxv:read::0,1000", reply ) || reply.empty ( ) || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) )
		return 0;

	int32_t width = state.wide ? 8 : 4;

	for ( int32_t at = 1; at + 2 * width <= reply.count ( ); at += 2 * width ) {

		uint64_t key = 0;
		uint64_t value = 0;

		for ( int32_t b = width - 1; b >= 0; b-- ) {

			key = ( key << 8 ) | static_cast < uint8_t > ( reply [ static_cast < size_t > ( at + b ) ] );
			value = ( value << 8 ) | static_cast < uint8_t > ( reply [ static_cast < size_t > ( at + width + b ) ] );

		}

		if ( key == 9 && value > state.entry_rva )
			return value - state.entry_rva;

		if ( key == 0 )
			break;

	}

	return 0;

}

void debugger::remote::read_executable ( char* out, int32_t room ) {

	base::list < char > reply;

	out [ 0 ] = 0;

	if ( !exchange ( "qXfer:exec-file:read::0,fff", reply ) || reply.count ( ) < 2 || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) )
		return;

	int32_t k = 0;

	for ( int32_t i = 1; i < reply.count ( ) && k < room - 1; i++ )
		out [ k++ ] = reply [ static_cast < size_t > ( i ) ];

	out [ k ] = 0;

}

void debugger::remote::detect_architecture ( ) {

	base::list < char > reply;

	if ( !exchange ( "qXfer:features:read:target.xml:0,ffff", reply ) || reply.empty ( ) || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) )
		return;

	terminate ( reply );

	if ( contains_bytes ( reply.data ( ), "x86-64" ) )
		state.wide = true;
	else if ( contains_bytes ( reply.data ( ), "i386" ) )
		state.wide = false;

}

bool debugger::remote::handshake ( ) {

	base::list < char > reply;

	if ( !exchange ( "qSupported:multiprocess+;swbreak+;hwbreak+;vContSupported+;xmlRegisters=i386", reply ) )
		return false;

	terminate ( reply );

	bool no_ack = false;

	for ( const char* at = reply.data ( ); *at; at++ ) {

		if ( begins_bytes ( at, "PacketSize=" ) ) {

			uint64_t size = 0;

			for ( const char* p = at + 11; hex_digit ( *p ) >= 0; p++ )
				size = ( size << 4 ) | static_cast < uint64_t > ( hex_digit ( *p ) );

			if ( size >= 256 && size <= ( 1 << 20 ) )
				state.link.packet_size = static_cast < int32_t > ( size );

		}

		no_ack = no_ack || begins_bytes ( at, "QStartNoAckMode+" );

	}

	if ( no_ack && exchange ( "QStartNoAckMode", reply ) && reply_ok ( reply ) )
		state.link.disable_acks ( );

	return true;

}
