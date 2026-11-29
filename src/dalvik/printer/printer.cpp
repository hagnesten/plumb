#include "dalvik/printer/printer.h"

const char dalvik::hex_lower [ 17 ] = "0123456789abcdef";

const char dalvik::hex_upper [ 17 ] = "0123456789ABCDEF";

void dalvik::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( digits [ --count ] );

}

void dalvik::put_hex ( text_line& out, uint64_t value, int32_t digits ) {

	const char* hex = hex_lower;
	int32_t length = 1;

	while ( length < 16 && ( value >> ( length * 4 ) ) )
		length++;

	length = digits > length ? digits : length;

	for ( int32_t i = length - 1; i >= 0; i-- )
		out.put ( static_cast < wchar_t > ( hex [ ( value >> ( i * 4 ) ) & 15 ] ) );

}

void dalvik::put_signed_hex ( text_line& out, int64_t value ) {

	uint64_t magnitude = static_cast < uint64_t > ( value );

	if ( value < 0 ) {

		out.put ( L'-' );
		magnitude = static_cast < uint64_t > ( 0 ) - magnitude;

	}

	out.put ( "0x" );
	put_hex ( out, magnitude, 0 );

}

void dalvik::put_register ( text_line& out, uint32_t reg ) {

	out.put ( L'v' );
	put_decimal ( out, reg );

}

const char* dalvik::reference_prefix ( kind type ) {

	switch ( type ) {

		case kind::STRING:
			return "string@";

		case kind::TYPE:
			return "type@";

		case kind::FIELD:
			return "field@";

		case kind::METHOD:
			return "method@";

		case kind::PROTO:
			return "proto@";

		case kind::CALL_SITE:
			return "call_site@";

		case kind::METHOD_HANDLE:
			return "method_handle@";

		default:
			return "";

	}

}

void dalvik::put_operand ( text_line& out, const instruction& ins, const operand& item, resolver name, const void* context ) {

	switch ( item.type ) {

		case kind::REG:
			put_register ( out, item.reg );
			break;

		case kind::LIST:

			out.put ( L'{' );

			for ( uint32_t i = 0; i < item.count; i++ ) {

				if ( i )
					out.put ( ", " );

				put_register ( out, item.regs [ i ] );

			}

			out.put ( L'}' );

			break;

		case kind::RANGE:

			out.put ( L'{' );

			if ( item.count ) {

				put_register ( out, item.reg );
				out.put ( " .. " );
				put_register ( out, static_cast < uint32_t > ( item.reg ) + item.count - 1 );

			}

			out.put ( L'}' );

			break;

		case kind::LITERAL:
		case kind::KEY:
			put_signed_hex ( out, item.value );
			break;

		case kind::WIDE:
			put_signed_hex ( out, item.value );
			out.put ( L'L' );
			break;

		case kind::COUNT:
			put_decimal ( out, static_cast < uint64_t > ( item.value ) );
			break;

		case kind::ELEMENT:
			put_signed_hex ( out, item.value );
			out.put ( item.width == 1 ? "t" : ( item.width == 2 ? "s" : ( item.width == 8 ? "L" : "" ) ) );
			break;

		case kind::BRANCH:

			out.put ( "loc_" );

			for ( int32_t i = 7; i >= 0; i-- )
				out.put ( static_cast < wchar_t > ( hex_upper [ ( static_cast < uint64_t > ( item.value ) >> ( i * 4 ) ) & 15 ] ) );

			break;

		case kind::STRING:
		case kind::TYPE:
		case kind::FIELD:
		case kind::METHOD:
		case kind::PROTO:
		case kind::CALL_SITE:
		case kind::METHOD_HANDLE: {

			wchar_t text [ 400 ];

			if ( name && name ( context, item.type, item.index, text, 400 ) ) {

				out.put ( text );

				break;

			}

			out.put ( reference_prefix ( item.type ) );
			put_decimal ( out, item.index );

			break;

		}

		default:
			break;

	}

}

void dalvik::format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver name, const void* context ) {

	text_line line = { out, room, 0 };

	out [ 0 ] = 0;
	line.put ( ins.name ? ins.name : "(bad)" );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		line.put ( i ? ", " : " " );
		put_operand ( line, ins, ins.operands [ i ], name, context );

	}

}
