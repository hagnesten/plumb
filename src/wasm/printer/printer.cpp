#include "wasm/printer/printer.h"
#include "base/leb/leb.h"
#include "base/writer/writer.h"
#include "wasm/decoder/decoder.h"

const char wasm::hex_digits [ 17 ] = "0123456789abcdef";

const char* const wasm::catch_names [ 4 ] = { "catch", "catch_ref", "catch_all", "catch_all_ref" };

const char* wasm::heap_text ( int64_t code ) {

	switch ( code ) {

		case -0x0C:
			return "noexn";

		case -0x0D:
			return "nofunc";

		case -0x0E:
			return "noextern";

		case -0x0F:
			return "none";

		case -0x10:
			return "func";

		case -0x11:
			return "extern";

		case -0x12:
			return "any";

		case -0x13:
			return "eq";

		case -0x14:
			return "i31";

		case -0x15:
			return "struct";

		case -0x16:
			return "array";

		case -0x17:
			return "exn";

		case -0x19:
			return "string";

		case -0x1A:
			return "stringview_wtf8";

		case -0x1E:
			return "stringview_wtf16";

		case -0x1F:
			return "stringview_iter";

		default:
			return nullptr;

	}

}

void wasm::put_named ( text_line& out, kind type, uint32_t index, uint64_t scope, resolver name, const void* context ) {

	wchar_t text [ 160 ];

	if ( name && name ( context, type, index, scope, text, 160 ) ) {

		if ( type == kind::STRING ) {

			put_quoted ( out, text );

			return;

		}

		out.put ( L'$' );
		out.put ( text );

		return;

	}

	put_decimal ( out, index );

}

void wasm::put_quoted ( text_line& out, const wchar_t* text ) {

	const char* hex = hex_digits;

	out.put ( L'"' );

	for ( int32_t i = 0; text [ i ]; i++ ) {

		wchar_t c = text [ i ];

		if ( c == L'"' || c == L'\\' ) {

			out.put ( L'\\' );
			out.put ( c );

		} else if ( c < 0x20 ) {

			out.put ( L'\\' );
			out.put ( static_cast < wchar_t > ( hex [ ( c >> 4 ) & 15 ] ) );
			out.put ( static_cast < wchar_t > ( hex [ c & 15 ] ) );

		} else
			out.put ( c );

	}

	out.put ( L'"' );

}

void wasm::put_trimmed ( text_line& out, double value ) {

	base::writer text;

	text.fixed ( value, 6 );

	const wchar_t* chars = text.text ( );
	int32_t length = text.size ( );
	bool point = false;

	for ( int32_t i = 0; i < length; i++ )
		point = point || chars [ i ] == L'.';

	while ( point && length > 1 && chars [ length - 1 ] == L'0' )
		length--;

	if ( point && length > 1 && chars [ length - 1 ] == L'.' )
		length--;

	for ( int32_t i = 0; i < length; i++ )
		out.put ( chars [ i ] );

}

void wasm::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( digits [ --count ] );

}

void wasm::put_signed ( text_line& out, int64_t value ) {

	if ( value < 0 ) {

		out.put ( L'-' );
		put_decimal ( out, static_cast < uint64_t > ( 0 ) - static_cast < uint64_t > ( value ) );

		return;

	}

	put_decimal ( out, static_cast < uint64_t > ( value ) );

}

void wasm::put_hex ( text_line& out, uint64_t value, int32_t digits ) {

	const char* hex = hex_digits;

	out.put ( "0x" );

	int32_t length = 1;

	while ( length < 16 && ( value >> ( length * 4 ) ) )
		length++;

	length = digits > length ? digits : length;

	for ( int32_t i = length - 1; i >= 0; i-- )
		out.put ( static_cast < wchar_t > ( hex [ ( value >> ( i * 4 ) ) & 15 ] ) );

}

void wasm::put_float ( text_line& out, uint64_t bits, bool wide ) {

	const char* hex = hex_digits;
	int32_t exponent_bits = wide ? 11 : 8;
	int32_t fraction_bits = wide ? 52 : 23;
	uint64_t sign = bits >> ( exponent_bits + fraction_bits );
	uint64_t exponent = ( bits >> fraction_bits ) & ( ( 1ull << exponent_bits ) - 1 );
	uint64_t fraction = bits & ( ( 1ull << fraction_bits ) - 1 );
	int64_t bias = wide ? 1023 : 127;

	if ( sign & 1 )
		out.put ( L'-' );

	if ( exponent == ( 1ull << exponent_bits ) - 1 ) {

		if ( !fraction ) {

			out.put ( "inf" );

			return;

		}

		out.put ( "nan" );

		if ( fraction != ( 1ull << ( fraction_bits - 1 ) ) ) {

			out.put ( L':' );
			put_hex ( out, fraction, 0 );

		}

		return;

	}

	if ( !exponent && !fraction ) {

		out.put ( "0x0p+0" );

		return;

	}

	int64_t power = exponent ? static_cast < int64_t > ( exponent ) - bias : 1 - bias;
	int32_t nibbles = wide ? 13 : 6;
	uint64_t aligned = wide ? fraction : fraction << 1;

	out.put ( exponent ? "0x1" : "0x0" );

	int32_t used = nibbles;

	while ( used > 0 && !( ( aligned >> ( ( nibbles - used ) * 4 ) ) & 15 ) )
		used--;

	if ( used ) {

		out.put ( L'.' );

		for ( int32_t i = 0; i < used; i++ )
			out.put ( static_cast < wchar_t > ( hex [ ( aligned >> ( ( nibbles - 1 - i ) * 4 ) ) & 15 ] ) );

	}

	out.put ( L'p' );
	out.put ( power < 0 ? L'-' : L'+' );
	put_decimal ( out, static_cast < uint64_t > ( power < 0 ? -power : power ) );

	double value = wide ? __builtin_bit_cast ( double, bits ) : static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( bits ) ) );
	double size = value < 0.0 ? -value : value;

	if ( size >= 0.000001 && size < 1000000000000.0 ) {

		out.put ( " (;=" );
		put_trimmed ( out, value );
		out.put ( ";)" );

	}

}

void wasm::put_heap ( text_line& out, int64_t code, resolver name, const void* context ) {

	if ( code >= 0 ) {

		put_named ( out, kind::TYPEDEF, static_cast < uint32_t > ( code ), 0, name, context );

		return;

	}

	const char* text = heap_text ( code );

	if ( text )
		out.put ( text );
	else
		put_signed ( out, code );

}

void wasm::put_value_type ( text_line& out, int64_t code, int64_t heap, resolver name, const void* context ) {

	if ( code == -0x1D || code == -0x1C ) {

		const char* shorthand = heap < 0 ? value_name ( heap ) : nullptr;

		if ( code == -0x1D && shorthand && *shorthand && heap_text ( heap ) ) {

			out.put ( shorthand );

			return;

		}

		out.put ( code == -0x1D ? "(ref null " : "(ref " );
		put_heap ( out, heap, name, context );
		out.put ( L')' );

		return;

	}

	const char* text = value_name ( code );

	if ( text )
		out.put ( text );
	else
		put_signed ( out, code );

}

void wasm::put_operand ( text_line& out, const instruction& ins, const operand& item, resolver name, const void* context ) {

	switch ( item.type ) {

		case kind::BLOCK: {

			bool labeled = block_label ( ins, name, context );

			if ( labeled ) {

				wchar_t text [ 160 ];

				name ( context, kind::BLOCK, 0, ins.address, text, 160 );
				out.put ( L'$' );
				out.put ( text );

			}

			if ( item.value == -0x40 )
				break;

			if ( labeled )
				out.put ( L' ' );

			if ( item.value >= 0 ) {

				out.put ( "(type " );
				put_named ( out, kind::TYPEDEF, static_cast < uint32_t > ( item.value ), 0, name, context );
				out.put ( L')' );

				break;

			}

			out.put ( "(result " );
			put_value_type ( out, item.value, static_cast < int64_t > ( item.extra ), name, context );
			out.put ( L')' );

			break;

		}

		case kind::DEPTH:
		case kind::NUMBER:
		case kind::LANE:
			put_decimal ( out, item.type == kind::LANE ? static_cast < uint64_t > ( item.value ) : item.index );
			break;

		case kind::LOCAL:
			put_named ( out, item.type, item.index, ins.address, name, context );
			break;

		case kind::FIELD:
			put_named ( out, item.type, item.index, item.extra, name, context );
			break;

		case kind::TAG:
		case kind::FUNCTION:
		case kind::GLOBAL:
		case kind::TABLE:
		case kind::MEMORY:
		case kind::DATA:
		case kind::ELEM:
		case kind::TYPEDEF:
		case kind::STRING:
			put_named ( out, item.type, item.index, 0, name, context );
			break;

		case kind::TYPE:
			out.put ( "(type " );
			put_named ( out, kind::TYPEDEF, item.index, 0, name, context );
			out.put ( L')' );
			break;

		case kind::REFTYPE:
			put_value_type ( out, item.extra ? -0x1D : -0x1C, item.value, name, context );
			break;

		case kind::TARGETS: {

			uint64_t at = item.at;

			for ( uint32_t i = 0; i < item.count; i++ ) {

				uint32_t depth = 0;

				if ( !base::read_u32 ( ins.bytes, ins.length, at, depth ) )
					break;

				put_decimal ( out, depth );
				out.put ( L' ' );

			}

			put_decimal ( out, ins.operands [ 1 ].index );

			break;

		}

		case kind::MEMARG: {

			bool spaced = false;

			if ( item.index ) {

				put_named ( out, kind::MEMORY, item.index, 0, name, context );
				spaced = true;

			}

			if ( item.value ) {

				if ( spaced )
					out.put ( L' ' );

				out.put ( "offset=" );
				put_decimal ( out, static_cast < uint64_t > ( item.value ) );
				spaced = true;

			}

			if ( item.extra != item.count ) {

				if ( spaced )
					out.put ( L' ' );

				out.put ( "align=" );
				put_decimal ( out, 1ull << item.extra );

			}

			break;

		}

		case kind::I32:
		case kind::I64:
			put_signed ( out, item.value );
			break;

		case kind::F32:
		case kind::F64:
			put_float ( out, item.extra, item.type == kind::F64 );
			break;

		case kind::VALUES: {

			uint64_t at = item.at;
			uint64_t end = ins.kind == role::LOCALS ? item.extra : ins.length;

			uint32_t ordinal = 0;

			if ( ins.kind != role::LOCALS && item.count )
				out.put ( "(result " );

			for ( uint32_t i = 0; i < item.count; i++ ) {

				uint32_t repeat = 1;
				int64_t value = 0;
				int64_t heap = 0;

				if ( ins.kind == role::LOCALS && !base::read_u32 ( ins.bytes, end, at, repeat ) )
					break;

				if ( !read_typed ( ins.bytes, end, at, value, heap ) )
					break;

				if ( i )
					out.put ( ins.kind == role::LOCALS ? L", " : L" " );

				bool named = false;
				wchar_t text [ 160 ];

				for ( uint32_t k = 0; ins.kind == role::LOCALS && name && k < repeat && k < 64 && !named; k++ )
					named = name ( context, kind::VALUES, ordinal + k, ins.address, text, 160 );

				if ( named ) {

					for ( uint32_t k = 0; k < repeat; k++ ) {

						if ( k )
							out.put ( L", " );

						if ( name ( context, kind::VALUES, ordinal + k, ins.address, text, 160 ) ) {

							out.put ( L'$' );
							out.put ( text );
							out.put ( L' ' );

						}

						put_value_type ( out, value, heap, name, context );

					}

					ordinal += repeat;

					continue;

				}

				ordinal += repeat;
				put_value_type ( out, value, heap, name, context );

				if ( repeat != 1 ) {

					out.put ( " x" );
					put_decimal ( out, repeat );

				}

			}

			if ( ins.kind != role::LOCALS && item.count )
				out.put ( L')' );

			break;

		}

		case kind::HEAP:

			put_heap ( out, item.value, name, context );
			break;

		case kind::V128: {

			out.put ( "i32x4" );

			for ( uint32_t lane = 0; lane < 4; lane++ ) {

				uint32_t value = 0;

				for ( uint32_t b = 0; b < 4; b++ )
					value |= static_cast < uint32_t > ( ins.bytes [ item.at + lane * 4 + b ] ) << ( b * 8 );

				out.put ( L' ' );
				put_hex ( out, value, 8 );

			}

			break;

		}

		case kind::SHUFFLE:

			for ( uint32_t lane = 0; lane < 16; lane++ ) {

				if ( lane )
					out.put ( L' ' );

				put_decimal ( out, ins.bytes [ item.at + lane ] );

			}

			break;

		case kind::CATCHES: {

			uint64_t at = item.at;

			for ( uint32_t i = 0; i < item.count && at < ins.length; i++ ) {

				uint8_t clause = ins.bytes [ at++ ];
				uint32_t tag = 0;
				uint32_t label = 0;

				if ( clause > 3 )
					break;

				if ( clause < 2 && !base::read_u32 ( ins.bytes, ins.length, at, tag ) )
					break;

				if ( !base::read_u32 ( ins.bytes, ins.length, at, label ) )
					break;

				if ( i )
					out.put ( L' ' );

				out.put ( L'(' );
				out.put ( catch_names [ clause ] );
				out.put ( L' ' );

				if ( clause < 2 ) {

					put_named ( out, kind::TAG, tag, 0, name, context );
					out.put ( L' ' );

				}

				put_decimal ( out, label );
				out.put ( L')' );

			}

			break;

		}

		default:
			break;

	}

}

bool wasm::block_label ( const instruction& ins, resolver name, const void* context ) {

	wchar_t text [ 160 ];

	return name && structured ( ins.kind ) && name ( context, kind::BLOCK, 0, ins.address, text, 160 );

}

int32_t wasm::visible_operands ( const instruction& ins, int32_t* out, resolver name, const void* context ) {

	int32_t count = 0;
	bool indirect = ins.opcode == 0x11 || ins.opcode == 0x13 || ins.opcode == 0xFC0008 || ins.opcode == 0xFC000C;

	for ( int32_t step = 0; step < ins.count; step++ ) {

		int32_t i = indirect && ins.count == 2 ? 1 - step : step;
		const operand& item = ins.operands [ i ];

		if ( item.type == kind::BLOCK && item.value == -0x40 && !block_label ( ins, name, context ) )
			continue;

		if ( item.type == kind::MEMARG && !item.index && !item.value && item.extra == item.count )
			continue;

		if ( item.type == kind::MEMORY && !item.index && !( ins.opcode == 0xFC000A && ( ins.operands [ 0 ].index || ins.operands [ 1 ].index ) ) )
			continue;

		if ( item.type == kind::TABLE && !item.index && ( ins.opcode == 0x11 || ins.opcode == 0x13 ) )
			continue;

		if ( ( item.type == kind::VALUES || item.type == kind::CATCHES ) && !item.count )
			continue;

		out [ count++ ] = i;

	}

	return count;

}

void wasm::format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver name, const void* context ) {

	text_line line = { out, room, 0 };
	int32_t shown [ 3 ];
	int32_t count = visible_operands ( ins, shown, name, context );

	out [ 0 ] = 0;
	line.put ( ins.name ? ins.name : "(bad)" );

	for ( int32_t i = 0; i < count; i++ ) {

		line.put ( L' ' );
		put_operand ( line, ins, ins.operands [ shown [ i ] ], name, context );

	}

}
