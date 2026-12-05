#include "debugger/wire/stub/stub.h"

wire::api debugger::replay_api ( wire::api call ) {

	switch ( call ) {

		case wire::api::SEND:
		case wire::api::SENDTO:
		case wire::api::WSA_SEND:
		case wire::api::RECV:
		case wire::api::RECVFROM:
		case wire::api::WSA_RECV:
			return wire::api::SEND;

		case wire::api::SSL_WRITE:
		case wire::api::SSL_READ:
			return wire::api::SSL_WRITE;

		default:
			return wire::api::COUNT;

	}

}

void debugger::put_bytes ( base::list < uint8_t >& out, uint64_t value, int32_t width ) {

	for ( int32_t i = 0; i < width; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void debugger::build_send_stub ( bool wide, bool standard_call, int32_t arguments, uint64_t function, uint64_t socket, uint64_t buffer, uint64_t length, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( wide ) {

		static const uint8_t prologue [ 4 ] = { 0x48, 0x83, 0xEC, 0x28 };

		for ( uint8_t b : prologue )
			out.push ( b );

		out.push ( 0x48 );
		out.push ( 0xB9 );
		put_bytes ( out, socket, 8 );
		out.push ( 0x48 );
		out.push ( 0xBA );
		put_bytes ( out, buffer, 8 );
		out.push ( 0x49 );
		out.push ( 0xB8 );
		put_bytes ( out, length, 8 );
		out.push ( 0x45 );
		out.push ( 0x31 );
		out.push ( 0xC9 );
		out.push ( 0x48 );
		out.push ( 0xB8 );
		put_bytes ( out, function, 8 );
		out.push ( 0xFF );
		out.push ( 0xD0 );
		out.push ( 0x48 );
		out.push ( 0x83 );
		out.push ( 0xC4 );
		out.push ( 0x28 );
		out.push ( 0xC3 );

		return;

	}

	if ( arguments >= 4 ) {

		out.push ( 0x6A );
		out.push ( 0x00 );

	}

	out.push ( 0x68 );
	put_bytes ( out, length, 4 );
	out.push ( 0x68 );
	put_bytes ( out, buffer, 4 );
	out.push ( 0x68 );
	put_bytes ( out, socket, 4 );
	out.push ( 0xB8 );
	put_bytes ( out, function, 4 );
	out.push ( 0xFF );
	out.push ( 0xD0 );

	if ( !standard_call ) {

		out.push ( 0x83 );
		out.push ( 0xC4 );
		out.push ( static_cast < uint8_t > ( arguments * 4 ) );

	}

	out.push ( 0xC2 );
	out.push ( 0x04 );
	out.push ( 0x00 );

}