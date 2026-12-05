#include "wire/decode/websocket/websocket.h"
#include "wire/decode/reader/reader.h"
#include "base/inflate/inflate.h"

bool wire::ws_frame_at ( const uint8_t* data, int32_t size, int32_t at, ws_frame& frame ) {

	if ( at + 2 > size )
		return false;

	uint8_t first = data [ at ];
	uint8_t second = data [ at + 1 ];
	uint8_t opcode = first & 15;

	if ( ( first & 0x30 ) || !( opcode <= 2 || ( opcode >= 8 && opcode <= 10 ) ) )
		return false;

	frame.start = at;
	frame.opcode = opcode;
	frame.fin = ( first & 0x80 ) != 0;
	frame.compressed = ( first & 0x40 ) != 0;
	frame.masked = ( second & 0x80 ) != 0;

	uint64_t length = second & 0x7F;
	int32_t header = 2;

	if ( length == 126 ) {

		if ( at + 4 > size )
			return false;

		length = load_u16 ( data + at + 2, true );
		header = 4;

		if ( length < 126 )
			return false;

	} else if ( length == 127 ) {

		if ( at + 10 > size )
			return false;

		length = load_u64 ( data + at + 2, true );
		header = 10;

		if ( length < 65536 )
			return false;

	}

	if ( frame.masked ) {

		if ( at + header + 4 > size )
			return false;

		for ( int32_t i = 0; i < 4; i++ )
			frame.key [ i ] = data [ at + header + i ];

		header += 4;

	}

	if ( opcode >= 8 && ( length > 125 || !frame.fin ) )
		return false;

	if ( length > static_cast < uint64_t > ( size - at - header ) )
		return false;

	frame.header = header;
	frame.length = static_cast < int32_t > ( length );

	return true;

}

const wchar_t* wire::ws_opcode_name ( uint8_t opcode ) {

	switch ( opcode ) {

		case 0: return L"continuation";
		case 1: return L"text";
		case 2: return L"binary";
		case 8: return L"close";
		case 9: return L"ping";
		case 10: return L"pong";
		default: return L"?";

	}

}

bool wire::decode_websocket ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out ) {

	out.kind = format::WEBSOCKET;
	out.nodes.clear ( );

	base::list < ws_frame > frames;
	int32_t at = 0;

	while ( at < size ) {

		ws_frame frame;

		if ( !ws_frame_at ( data, size, at, frame ) )
			return false;

		frames.push ( frame );
		at += frame.header + frame.length;

	}

	if ( frames.empty ( ) || at != size )
		return false;

	int32_t masked = 0;
	int32_t texts = 0;

	for ( int32_t f = 0; f < frames.count ( ); f++ ) {

		const ws_frame& frame = frames [ static_cast < size_t > ( f ) ];
		base::list < uint8_t > payload;

		payload.resize ( static_cast < size_t > ( frame.length ) );

		for ( int32_t i = 0; i < frame.length; i++ )
			payload [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( data [ frame.start + frame.header + i ] ^ ( frame.masked ? frame.key [ i & 3 ] : 0 ) );

		if ( frame.compressed && frame.length ) {

			base::list < uint8_t > tail;
			base::list < uint8_t > plain;

			for ( uint8_t b : payload )
				tail.push ( b );

			tail.push ( 0 );
			tail.push ( 0 );
			tail.push ( 0xFF );
			tail.push ( 0xFF );

			if ( base::inflate ( tail.data ( ), static_cast < uint64_t > ( tail.count ( ) ), plain, 64ull << 20 ) )
				payload = base::move ( plain );

		}

		masked += frame.masked ? 1 : 0;

		base::writer label;
		base::writer value;

		label.add ( L"frame " ).number ( f + 1 );
		value.add ( ws_opcode_name ( frame.opcode ) ).add ( frame.fin ? L"" : L", more follows" ).add ( frame.masked ? L", masked" : L"" ).add ( frame.compressed ? L", deflate" : L"" ).add ( L", " ).number ( payload.count ( ) ).add ( payload.count ( ) == 1 ? L" byte" : L" bytes" );
		add_node ( out, 0, label.text ( ), value.text ( ), frame.start, frame.header + frame.length );

		if ( payload.empty ( ) )
			continue;

		if ( frame.opcode == 8 && payload.count ( ) >= 2 ) {

			base::writer reason;

			reason.number ( load_u16 ( payload.data ( ), true ) );

			if ( payload.count ( ) > 2 ) {

				reason.add ( L" " );
				quote_bytes ( payload.data ( ) + 2, payload.count ( ) - 2, reason );

			}

			add_node ( out, 1, L"close code", reason.text ( ), frame.start + frame.header, frame.length );

			continue;

		}

		if ( frame.opcode == 1 ) {

			if ( !valid_utf8 ( payload.data ( ), payload.count ( ) ) )
				return false;

			texts++;

		}

		decode_options inner = options;
		decoded nested;

		inner.forced = format::COUNT;
		inner.nesting++;
		inner.exclude |= ( 1u << static_cast < uint32_t > ( format::WEBSOCKET ) ) | ( 1u << static_cast < uint32_t > ( format::HTTP ) );
		decode_any ( payload.data ( ), payload.count ( ), inner, nested );

		int32_t first = out.nodes.count ( );

		graft ( out, nested, 1, frame.start + frame.header );

		if ( frame.masked || frame.compressed ) {

			for ( int32_t i = first; i < out.nodes.count ( ); i++ ) {

				out.nodes [ static_cast < size_t > ( i ) ].start = frame.start + frame.header;
				out.nodes [ static_cast < size_t > ( i ) ].length = frame.length;

			}

		}

	}

	out.score = 32 + ( masked ? 20 : 0 ) + ( texts ? 8 : 0 ) + ( frames.count ( ) > 1 ? 10 : 0 );

	return true;

}