#include "wire/decode/http/http.h"
#include "wire/decode/reader/reader.h"
#include "base/inflate/inflate.h"

bool wire::http_start ( const uint8_t* data, int32_t size ) {

	static const char* const starts [ 10 ] = { "GET ", "POST ", "PUT ", "DELETE ", "HEAD ", "OPTIONS ", "PATCH ", "CONNECT ", "TRACE ", "HTTP/1." };

	for ( const char* start : starts ) {

		int32_t i = 0;

		while ( start [ i ] && i < size && data [ i ] == static_cast < uint8_t > ( start [ i ] ) )
			i++;

		if ( !start [ i ] )
			return true;

	}

	return false;

}

bool wire::header_is ( const uint8_t* line, int32_t length, const char* name, int32_t& value_at ) {

	int32_t i = 0;

	for ( ; name [ i ]; i++ ) {

		if ( i >= length )
			return false;

		uint8_t a = line [ i ];
		uint8_t b = static_cast < uint8_t > ( name [ i ] );

		if ( a >= 'A' && a <= 'Z' )
			a = static_cast < uint8_t > ( a + 32 );

		if ( a != b )
			return false;

	}

	if ( i >= length || line [ i ] != ':' )
		return false;

	i++;

	while ( i < length && line [ i ] == ' ' )
		i++;

	value_at = i;

	return true;

}

bool wire::dechunk ( const uint8_t* data, int32_t size, base::list < uint8_t >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( at < size ) {

		uint64_t length = 0;
		int32_t digits = 0;

		while ( at < size ) {

			uint8_t c = data [ at ];
			int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : ( c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1 ) );

			if ( digit < 0 )
				break;

			length = length * 16 + static_cast < uint64_t > ( digit );
			digits++;
			at++;

		}

		while ( at < size && data [ at ] != '\n' )
			at++;

		if ( !digits || at >= size )
			return false;

		at++;

		if ( !length )
			return true;

		if ( length > static_cast < uint64_t > ( size - at ) )
			return false;

		for ( uint64_t i = 0; i < length; i++ )
			out.push ( data [ at + static_cast < int32_t > ( i ) ] );

		at += static_cast < int32_t > ( length );

		if ( at + 2 <= size && data [ at ] == '\r' && data [ at + 1 ] == '\n' )
			at += 2;

	}

	return true;

}

bool wire::decode_http ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out ) {

	out.kind = format::HTTP;
	out.nodes.clear ( );

	if ( !http_start ( data, size ) )
		return false;

	int32_t at = 0;
	int32_t line_end = 0;

	while ( line_end < size && data [ line_end ] != '\n' )
		line_end++;

	base::text start_line;
	int32_t trimmed = line_end > 0 && data [ line_end - 1 ] == '\r' ? line_end - 1 : line_end;

	text_from_utf8 ( data, trimmed, start_line );

	bool response = data [ 0 ] == 'H';

	add_node ( out, 0, response ? L"response" : L"request", start_line.get ( ), 0, line_end < size ? line_end + 1 : line_end );
	at = line_end + 1;

	int64_t content_length = -1;
	bool chunked = false;
	bool gzip = false;
	bool complete = false;

	while ( at < size ) {

		int32_t end = at;

		while ( end < size && data [ end ] != '\n' )
			end++;

		int32_t stop = end > at && data [ end - 1 ] == '\r' ? end - 1 : end;

		if ( stop == at ) {

			at = end + 1;
			complete = true;

			break;

		}

		int32_t colon = at;

		while ( colon < stop && data [ colon ] != ':' )
			colon++;

		base::text name;
		base::text value;
		int32_t value_at = colon + 1;

		while ( value_at < stop && data [ value_at ] == ' ' )
			value_at++;

		text_from_utf8 ( data + at, colon - at, name );
		text_from_utf8 ( data + value_at, stop - value_at > 0 ? stop - value_at : 0, value );
		add_node ( out, 1, name.get ( ), value.get ( ), at, end - at + 1 );

		int32_t offset = 0;

		if ( header_is ( data + at, stop - at, "content-length", offset ) ) {

			content_length = 0;

			for ( int32_t i = at + offset; i < stop && data [ i ] >= '0' && data [ i ] <= '9'; i++ )
				content_length = content_length * 10 + ( data [ i ] - '0' );

		} else if ( header_is ( data + at, stop - at, "transfer-encoding", offset ) )
			chunked = stop - ( at + offset ) >= 7 && ( data [ at + offset ] == 'c' || data [ at + offset ] == 'C' );
		else if ( header_is ( data + at, stop - at, "content-encoding", offset ) )
			gzip = stop - ( at + offset ) >= 4 && ( data [ at + offset ] == 'g' || data [ at + offset ] == 'G' );

		at = end + 1;

	}

	out.score = complete ? 90 : 70;

	if ( !complete || at >= size )
		return true;

	base::list < uint8_t > body;
	int32_t body_start = at;
	int32_t body_size = size - at;

	if ( content_length >= 0 && content_length < body_size )
		body_size = static_cast < int32_t > ( content_length );

	if ( chunked )
		dechunk ( data + body_start, size - body_start, body );
	else {

		for ( int32_t i = 0; i < body_size; i++ )
			body.push ( data [ body_start + i ] );

	}

	if ( gzip && body.count ( ) > 18 && body [ 0 ] == 0x1F && body [ 1 ] == 0x8B ) {

		int32_t header = 10;
		uint8_t flags = body [ 3 ];

		if ( flags & 4 )
			header += 2 + ( body [ 10 ] | ( body [ 11 ] << 8 ) );

		for ( int32_t bit = 8; bit <= 16; bit <<= 1 ) {

			if ( flags & bit ) {

				while ( header < body.count ( ) && body [ static_cast < size_t > ( header ) ] )
					header++;

				header++;

			}

		}

		base::list < uint8_t > plain;

		if ( header < body.count ( ) && base::inflate ( body.data ( ) + header, static_cast < uint64_t > ( body.count ( ) - header ), plain, 64ull << 20 ) )
			body = base::move ( plain );

	}

	base::writer summary;

	summary.number ( body.count ( ) ).add ( body.count ( ) == 1 ? L" byte" : L" bytes" );

	if ( chunked )
		summary.add ( L", chunked" );

	if ( gzip )
		summary.add ( L", gzip" );

	int32_t slot = out.nodes.count ( );

	add_node ( out, 0, L"body", summary.text ( ), body_start, size - body_start );

	if ( body.empty ( ) )
		return true;

	decode_options inner = options;
	decoded nested;

	inner.forced = format::COUNT;
	inner.nesting++;
	inner.exclude |= 1u << static_cast < uint32_t > ( format::HTTP );
	decode_any ( body.data ( ), body.count ( ), inner, nested );

	base::writer kind;

	kind.add ( summary.text ( ) ).add ( L", " ).add ( format_name ( nested.kind ) );
	out.nodes [ static_cast < size_t > ( slot ) ].value.set ( kind.text ( ) );
	graft ( out, nested, 1, chunked || gzip ? 0 : body_start );

	if ( chunked || gzip ) {

		for ( int32_t i = slot + 1; i < out.nodes.count ( ); i++ ) {

			out.nodes [ static_cast < size_t > ( i ) ].start = body_start;
			out.nodes [ static_cast < size_t > ( i ) ].length = size - body_start;

		}

	}

	return true;

}