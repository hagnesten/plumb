#include "wire/decode/guess/guess.h"
#include "wire/decode/protobuf/protobuf.h"
#include "wire/decode/msgpack/msgpack.h"
#include "wire/decode/cbor/cbor.h"
#include "wire/decode/bson/bson.h"
#include "wire/decode/http/http.h"
#include "wire/decode/websocket/websocket.h"
#include "wire/decode/framing/framing.h"
#include "wire/decode/json/json.h"
#include "wire/decode/reader/reader.h"

void wire::graft ( decoded& into, const decoded& inner, int32_t depth, int32_t offset ) {

	for ( const node& item : inner.nodes ) {

		node& made = into.nodes.emplace ( );

		made.depth = item.depth + depth;
		made.label.set ( item.label.get ( ) );
		made.value.set ( item.value.get ( ) );
		made.start = item.start + offset;
		made.length = item.length;

	}

}

bool wire::decode_text ( const uint8_t* data, int32_t size, decoded& out ) {

	out.kind = format::TEXT;
	out.nodes.clear ( );

	if ( !mostly_text ( data, size ) )
		return false;

	int32_t start = 0;
	int32_t line = 1;

	for ( int32_t i = 0; i <= size; i++ ) {

		if ( i < size && data [ i ] != '\n' )
			continue;

		int32_t end = i;

		if ( end > start && data [ end - 1 ] == '\r' )
			end--;

		if ( end > start || i < size ) {

			base::writer label;
			base::text value;

			label.add ( L"line " ).number ( line );
			text_from_utf8 ( data + start, end - start, value );
			add_node ( out, 0, label.text ( ), value.get ( ), start, i - start + ( i < size ? 1 : 0 ) );

		}

		line++;
		start = i + 1;

		if ( out.nodes.count ( ) >= 2000 )
			break;

	}

	out.score = 12;

	return true;

}

void wire::decode_raw ( const uint8_t* data, int32_t size, decoded& out ) {

	out.kind = format::RAW;
	out.nodes.clear ( );
	out.score = 1;

	base::writer value;

	value.number ( size ).add ( size == 1 ? L" byte" : L" bytes" );
	add_node ( out, 0, L"data", value.text ( ), 0, size );

	for ( int32_t at = 0; at < size && at < 4096; at += 16 ) {

		base::writer label;
		base::writer row;
		int32_t take = size - at < 16 ? size - at : 16;

		label.hex ( static_cast < uint64_t > ( at ), 4 );
		hex_bytes ( data + at, take, row );
		add_node ( out, 1, label.text ( ), row.text ( ), at, take );

	}

}

bool wire::decode_as ( format kind, const uint8_t* data, int32_t size, const decode_options& options, decoded& out ) {

	switch ( kind ) {

		case format::TEXT: return decode_text ( data, size, out );
		case format::JSON: return decode_json ( data, size, out );

		case format::PROTOBUF: {

			int32_t message = options.message;

			if ( options.schema && message < 0 )
				message = match_message ( *options.schema, data, size );

			return decode_protobuf ( data, size, options.schema, message, out );

		}

		case format::MSGPACK: return decode_msgpack ( data, size, out );
		case format::CBOR: return decode_cbor ( data, size, out );
		case format::BSON: return decode_bson ( data, size, out );
		case format::FRAMED: return decode_framed ( data, size, options, out );
		case format::HTTP: return decode_http ( data, size, options, out );
		case format::WEBSOCKET: return decode_websocket ( data, size, options, out );
		case format::RAW: decode_raw ( data, size, out ); return true;
		default: return false;

	}

}

void wire::decode_any ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out ) {

	if ( options.forced != format::COUNT && decode_as ( options.forced, data, size, options, out ) )
		return;

	static const format order [ 9 ] = { format::HTTP, format::WEBSOCKET, format::JSON, format::BSON, format::FRAMED, format::PROTOBUF, format::MSGPACK, format::CBOR, format::TEXT };
	decoded best;
	bool found = false;

	for ( format kind : order ) {

		if ( options.exclude & ( 1u << static_cast < uint32_t > ( kind ) ) )
			continue;

		if ( options.nesting >= nesting_limit && ( kind == format::FRAMED || kind == format::HTTP || kind == format::WEBSOCKET ) )
			continue;

		decoded trial;

		if ( !decode_as ( kind, data, size, options, trial ) )
			continue;

		if ( !found || trial.score > best.score ) {

			best = base::move ( trial );
			found = true;

		}

	}

	if ( found && best.score >= 10 ) {

		out = base::move ( best );

		return;

	}

	decode_raw ( data, size, out );

}