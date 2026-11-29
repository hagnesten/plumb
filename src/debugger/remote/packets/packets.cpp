#include "debugger/remote/packets/packets.h"
#include "platform/network/network.h"

int32_t debugger::remote::hex_digit ( char value ) {

	if ( value >= '0' && value <= '9' )
		return value - '0';

	if ( value >= 'a' && value <= 'f' )
		return value - 'a' + 10;

	if ( value >= 'A' && value <= 'F' )
		return value - 'A' + 10;

	return -1;

}

bool debugger::remote::parse_hex ( const char* text, int32_t length, uint64_t& value ) {

	value = 0;

	if ( length <= 0 || length > 16 )
		return false;

	for ( int32_t i = 0; i < length; i++ ) {

		int32_t digit = hex_digit ( text [ i ] );

		if ( digit < 0 )
			return false;

		value = ( value << 4 ) | static_cast < uint64_t > ( digit );

	}

	return true;

}

void debugger::remote::add_hex ( base::list < char >& out, uint64_t value ) {

	static const char digits [ ] = "0123456789abcdef";
	char text [ 16 ];
	int32_t count = 0;

	do {

		text [ count++ ] = digits [ value & 15 ];
		value >>= 4;

	} while ( value );

	while ( count )
		out.push ( text [ --count ] );

}

void debugger::remote::add_bytes_hex ( base::list < char >& out, const void* data, int32_t size ) {

	static const char digits [ ] = "0123456789abcdef";
	const uint8_t* bytes = static_cast < const uint8_t* > ( data );

	for ( int32_t i = 0; i < size; i++ ) {

		out.push ( digits [ bytes [ i ] >> 4 ] );
		out.push ( digits [ bytes [ i ] & 15 ] );

	}

}

int32_t debugger::remote::decode_hex_bytes ( const char* text, int32_t length, uint8_t* out, int32_t room ) {

	int32_t made = 0;

	for ( int32_t i = 0; i + 1 < length && made < room; i += 2 ) {

		int32_t high = hex_digit ( text [ i ] );
		int32_t low = hex_digit ( text [ i + 1 ] );

		if ( high < 0 || low < 0 )
			return made;

		out [ made++ ] = static_cast < uint8_t > ( high * 16 + low );

	}

	return made;

}

void debugger::remote::add_text ( base::list < char >& out, const char* text ) {

	for ( ; text && *text; text++ )
		out.push ( *text );

}

bool debugger::remote::starts ( const base::list < char >& packet, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ]; i++ ) {

		if ( i >= packet.count ( ) || packet [ static_cast < size_t > ( i ) ] != text [ i ] )
			return false;

	}

	return true;

}

void debugger::remote::frame ( const char* body, int32_t length, base::list < char >& out ) {

	static const char digits [ ] = "0123456789abcdef";
	uint32_t sum = 0;

	out.clear ( );
	out.push ( '$' );

	for ( int32_t i = 0; i < length; i++ ) {

		char value = body [ i ];

		if ( value == '$' || value == '#' || value == '}' || value == '*' ) {

			out.push ( '}' );
			sum += static_cast < uint8_t > ( '}' );
			value = static_cast < char > ( value ^ 0x20 );

		}

		out.push ( value );
		sum += static_cast < uint8_t > ( value );

	}

	out.push ( '#' );
	out.push ( digits [ ( sum >> 4 ) & 15 ] );
	out.push ( digits [ sum & 15 ] );

}

bool debugger::remote::unframe ( const uint8_t* data, int32_t size, int32_t& used, base::list < char >& out, bool& checksum_ok ) {

	used = 0;
	checksum_ok = false;
	out.clear ( );

	int32_t start = 0;

	while ( start < size && data [ start ] != '$' && data [ start ] != '%' )
		start++;

	if ( start >= size ) {

		used = size;

		return false;

	}

	int32_t end = start + 1;

	while ( end < size && data [ end ] != '#' )
		end++;

	if ( end + 3 > size ) {

		used = start;

		return false;

	}

	uint32_t sum = 0;
	char previous = 0;

	for ( int32_t i = start + 1; i < end; i++ ) {

		uint8_t value = data [ i ];

		sum += value;

		if ( value == '}' && i + 1 < end ) {

			i++;
			sum += data [ i ];
			previous = static_cast < char > ( data [ i ] ^ 0x20 );
			out.push ( previous );

			continue;

		}

		if ( value == '*' && i + 1 < end && !out.empty ( ) ) {

			i++;
			sum += data [ i ];

			int32_t repeat = static_cast < int32_t > ( data [ i ] ) - 29;

			for ( int32_t k = 0; k < repeat && k < 4096; k++ )
				out.push ( previous );

			continue;

		}

		previous = static_cast < char > ( value );
		out.push ( previous );

	}

	int32_t high = hex_digit ( static_cast < char > ( data [ end + 1 ] ) );
	int32_t low = hex_digit ( static_cast < char > ( data [ end + 2 ] ) );

	checksum_ok = high >= 0 && low >= 0 && static_cast < uint32_t > ( high * 16 + low ) == ( sum & 0xFF );
	used = end + 3;

	if ( data [ start ] == '%' ) {

		out.clear ( );
		checksum_ok = false;

		return false;

	}

	return true;

}

bool debugger::remote::connection::open ( const char* host, uint16_t port ) {

	close ( );
	socket = platform::tcp_connect ( host, port, 5000 );
	acks = true;
	pending.clear ( );
	read_at = 0;
	console.clear ( );

	return socket != platform::no_socket;

}

void debugger::remote::connection::close ( ) {

	if ( socket != platform::no_socket )
		platform::tcp_close ( socket );

	socket = platform::no_socket;

}

bool debugger::remote::connection::connected ( ) const {

	return socket != platform::no_socket;

}

void debugger::remote::connection::disable_acks ( ) {

	acks = false;

}

bool debugger::remote::connection::fill ( int32_t timeout_ms ) {

	if ( read_at > 0 && read_at >= pending.count ( ) ) {

		pending.clear ( );
		read_at = 0;

	}

	uint8_t buffer [ 8192 ];
	int32_t got = platform::tcp_receive ( socket, buffer, sizeof ( buffer ), timeout_ms );

	if ( got < 0 ) {

		close ( );

		return false;

	}

	for ( int32_t i = 0; i < got; i++ )
		pending.push ( buffer [ i ] );

	return got > 0;

}

int32_t debugger::remote::connection::next_byte ( int32_t timeout_ms ) {

	if ( read_at >= pending.count ( ) && !fill ( timeout_ms ) )
		return -1;

	return pending [ static_cast < size_t > ( read_at++ ) ];

}

bool debugger::remote::connection::send ( const char* body, int32_t length ) {

	if ( !connected ( ) )
		return false;

	base::list < char > framed;

	frame ( body, length, framed );

	for ( int32_t attempt = 0; attempt < 3; attempt++ ) {

		if ( !platform::tcp_send ( socket, framed.data ( ), framed.count ( ) ) ) {

			close ( );

			return false;

		}

		if ( !acks )
			return true;

		while ( true ) {

			int32_t value = next_byte ( 2000 );

			if ( value < 0 )
				return false;

			if ( value == '+' )
				return true;

			if ( value == '-' )
				break;

			if ( value == '$' || value == '%' ) {

				read_at--;

				return true;

			}

		}

	}

	return false;

}

bool debugger::remote::connection::send ( const char* body ) {

	int32_t length = 0;

	while ( body [ length ] )
		length++;

	return send ( body, length );

}

bool debugger::remote::connection::receive ( base::list < char >& out, int32_t timeout_ms ) {

	while ( connected ( ) ) {

		int32_t used = 0;
		bool checksum_ok = false;
		int32_t available = pending.count ( ) - read_at;
		bool found = available > 0 && unframe ( pending.data ( ) + read_at, available, used, out, checksum_ok );

		if ( found ) {

			read_at += used;

			if ( acks )
				platform::tcp_send ( socket, checksum_ok ? "+" : "-", 1 );

			if ( !checksum_ok )
				continue;

			if ( out.count ( ) > 1 && out [ 0 ] == 'O' && out [ 1 ] != 'K' ) {

				uint8_t bytes [ 2048 ];
				int32_t made = decode_hex_bytes ( out.data ( ) + 1, out.count ( ) - 1, bytes, sizeof ( bytes ) );

				for ( int32_t i = 0; i < made; i++ )
					console.push ( static_cast < char > ( bytes [ i ] ) );

				continue;

			}

			out.push ( 0 );
			out.pop ( );

			return true;

		}

		read_at += used;

		if ( !fill ( timeout_ms ) )
			return false;

	}

	return false;

}

bool debugger::remote::connection::exchange ( const char* body, base::list < char >& out, int32_t timeout_ms ) {

	return send ( body ) && receive ( out, timeout_ms );

}

bool debugger::remote::connection::interrupt ( ) {

	return connected ( ) && platform::tcp_send ( socket, "\x03", 1 );

}

bool debugger::remote::connection::poll_stop ( base::list < char >& out, int32_t timeout_ms ) {

	return receive ( out, timeout_ms );

}

bool debugger::remote::connection::take_console ( base::list < char >& out ) {

	out.clear ( );

	if ( console.empty ( ) )
		return false;

	for ( char value : console )
		out.push ( value );

	console.clear ( );

	return true;

}

const debugger::remote::packet_case debugger::remote::packet_cases [ ] = {
	{ "$OK#9a", "OK", true },
	{ "+$OK#9a", "OK", true },
	{ "$T05thread:01;#07", "T05thread:01;", true },
	{ "$0* 1#ab", "00001", true },
	{ "$}]#da", "}", true },
	{ "$OK#00", "OK", false },
};

const int32_t debugger::remote::packet_case_count = static_cast < int32_t > ( sizeof ( packet_cases ) / sizeof ( packet_cases [ 0 ] ) );

int32_t debugger::remote::self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t total = packet_case_count;
	base::list < char > out;
	base::list < char > framed;

	for ( int32_t i = 0; i < packet_case_count; i++ ) {

		const packet_case& item = packet_cases [ i ];
		int32_t size = 0;

		while ( item.wire [ size ] )
			size++;

		int32_t used = 0;
		bool checksum_ok = false;
		bool found = unframe ( reinterpret_cast < const uint8_t* > ( item.wire ), size, used, out, checksum_ok );
		int32_t length = 0;

		while ( item.body [ length ] )
			length++;

		bool same = out.count ( ) == length;

		for ( int32_t k = 0; same && k < length; k++ )
			same = out [ static_cast < size_t > ( k ) ] == item.body [ k ];

		if ( !found || checksum_ok != item.ok || ( item.ok && !same ) || used != size )
			failures++;

		for ( int32_t cut = 0; cut < size; cut++ )
			unframe ( reinterpret_cast < const uint8_t* > ( item.wire ), cut, used, out, checksum_ok );

	}

	const char* bodies [ ] = { "m1000,4", "M10,2:}$", "qSupported:swbreak+;hwbreak+" };

	for ( const char* body : bodies ) {

		int32_t length = 0;

		while ( body [ length ] )
			length++;

		frame ( body, length, framed );

		int32_t used = 0;
		bool checksum_ok = false;
		bool found = unframe ( reinterpret_cast < const uint8_t* > ( framed.data ( ) ), framed.count ( ), used, out, checksum_ok );
		bool same = found && checksum_ok && out.count ( ) == length;

		for ( int32_t k = 0; same && k < length; k++ )
			same = out [ static_cast < size_t > ( k ) ] == body [ k ];

		if ( !same )
			failures++;

		total++;

	}

	if ( report && room > 0 ) {

		const char* text = failures ? "gdb remote: framing tests failed" : "gdb remote: framing tests passed, 0 failed";
		int32_t k = 0;

		for ( ; text [ k ] && k < room - 1; k++ )
			report [ k ] = static_cast < wchar_t > ( text [ k ] );

		report [ k ] = 0;

	}

	return failures;

}
