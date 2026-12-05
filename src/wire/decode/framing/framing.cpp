#include "wire/decode/framing/framing.h"
#include "wire/decode/reader/reader.h"

const wchar_t* wire::prefix_name ( prefix kind ) {

	static const wchar_t* const names [ static_cast < int32_t > ( prefix::COUNT ) ] = { L"32-bit big-endian length", L"32-bit little-endian length", L"16-bit big-endian length", L"16-bit little-endian length", L"varint length", L"32-bit big-endian length with header" };
	int32_t index = static_cast < int32_t > ( kind );

	return index >= 0 && index < static_cast < int32_t > ( prefix::COUNT ) ? names [ index ] : L"?";

}

bool wire::split_frames ( const uint8_t* data, int32_t size, prefix kind, base::list < frame_span >& frames ) {

	frames.clear ( );

	int32_t at = 0;

	while ( at < size ) {

		frame_span span;
		uint64_t length = 0;
		int32_t header = 0;

		span.start = at;

		switch ( kind ) {

			case prefix::U32_BIG:
			case prefix::U32_LITTLE:
			case prefix::U32_BIG_WITH_HEADER:

				if ( at + 4 > size )
					return false;

				length = load_u32 ( data + at, kind != prefix::U32_LITTLE );
				header = 4;

				if ( kind == prefix::U32_BIG_WITH_HEADER ) {

					if ( length < 4 )
						return false;

					length -= 4;

				}

				break;

			case prefix::U16_BIG:
			case prefix::U16_LITTLE:

				if ( at + 2 > size )
					return false;

				length = load_u16 ( data + at, kind == prefix::U16_BIG );
				header = 2;

				break;

			case prefix::VARINT: {

				int32_t p = at;

				if ( !read_varint ( data, size, p, length ) )
					return false;

				header = p - at;

				break;

			}

			default: return false;

		}

		if ( !length || length > static_cast < uint64_t > ( size - at - header ) )
			return false;

		span.header = header;
		span.length = static_cast < int32_t > ( length );
		frames.push ( span );
		at += header + span.length;

		if ( frames.count ( ) > 4096 )
			return false;

	}

	return !frames.empty ( );

}

bool wire::decode_framed ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out ) {

	out.kind = format::FRAMED;
	out.nodes.clear ( );

	if ( size < 3 )
		return false;

	base::list < frame_span > best;
	prefix chosen = prefix::COUNT;

	for ( int32_t k = 0; k < static_cast < int32_t > ( prefix::COUNT ); k++ ) {

		base::list < frame_span > frames;

		if ( !split_frames ( data, size, static_cast < prefix > ( k ), frames ) )
			continue;

		if ( frames [ 0 ].header == 1 && frames.count ( ) == 1 && size < 8 )
			continue;

		if ( chosen == prefix::COUNT || frames.count ( ) > best.count ( ) ) {

			best = base::move ( frames );
			chosen = static_cast < prefix > ( k );

		}

	}

	if ( chosen == prefix::COUNT )
		return false;

	int32_t inner_score = 0;

	for ( int32_t f = 0; f < best.count ( ); f++ ) {

		const frame_span& span = best [ static_cast < size_t > ( f ) ];
		base::writer label;
		base::writer value;
		decode_options inner = options;
		decoded nested;

		inner.forced = format::COUNT;
		inner.nesting++;
		inner.exclude |= 1u << static_cast < uint32_t > ( format::FRAMED );
		decode_any ( data + span.start + span.header, span.length, inner, nested );
		inner_score += nested.score;

		label.add ( L"frame " ).number ( f + 1 );
		value.number ( span.length ).add ( span.length == 1 ? L" byte, " : L" bytes, " ).add ( format_name ( nested.kind ) );
		add_node ( out, 0, label.text ( ), value.text ( ), span.start, span.header + span.length );
		graft ( out, nested, 1, span.start + span.header );

	}

	base::writer title;

	title.add ( prefix_name ( chosen ) );
	out.nodes.insert ( 0, node ( ) );
	out.nodes [ 0 ].label.set ( L"framing" );
	out.nodes [ 0 ].value.set ( title.text ( ) );
	out.nodes [ 0 ].length = size;

	int32_t header = best [ 0 ].header;

	out.score = 24 + ( best.count ( ) > 1 ? 20 : 0 ) + ( header >= 4 ? 8 : 0 ) + inner_score / best.count ( ) / 2;

	return true;

}