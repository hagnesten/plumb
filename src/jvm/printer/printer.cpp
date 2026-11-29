#include "jvm/printer/printer.h"

void jvm::put_decimal ( text_line& out, int64_t value ) {

	wchar_t digits [ 24 ];
	int32_t count = 0;
	uint64_t magnitude = value < 0 ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );

	if ( value < 0 )
		out.put ( L'-' );

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + magnitude % 10 );
		magnitude /= 10;

	} while ( magnitude && count < 24 );

	while ( count )
		out.put ( digits [ --count ] );

}

void jvm::put_label ( text_line& out, const instruction& ins, uint64_t target, resolver* names ) {

	wchar_t name [ 200 ];

	if ( names && names->label ( target, name, 200 ) ) {

		out.put ( name );

		return;

	}

	put_decimal ( out, static_cast < int64_t > ( target ) - static_cast < int64_t > ( ins.origin ) );

}

void jvm::put_operand ( text_line& out, const instruction& ins, resolver* names ) {

	switch ( ins.kind ) {

		case operand::INT8:
		case operand::INT16:
			put_decimal ( out, ins.value );
			break;

		case operand::POOL8:
		case operand::POOL16:
		case operand::DYNAMIC:
			out.put ( L'#' );
			put_decimal ( out, ins.index );
			break;

		case operand::POOL_COUNT:
		case operand::DIMENSIONS:
			out.put ( L'#' );
			put_decimal ( out, ins.index );
			out.put ( L", " );
			put_decimal ( out, ins.value );
			break;

		case operand::LOCAL:
			put_decimal ( out, ins.index );
			break;

		case operand::INCREMENT:
			put_decimal ( out, ins.index );
			out.put ( L", " );
			put_decimal ( out, ins.value );
			break;

		case operand::BRANCH16:
		case operand::BRANCH32:
			put_label ( out, ins, ins.target ( ), names );
			break;

		case operand::ARRAY:

			if ( ins.value >= 4 && ins.value < 12 )
				out.put ( array_types [ ins.value ] );
			else
				put_decimal ( out, ins.value );

			break;

		case operand::TABLE:
		case operand::LOOKUP:

			out.put ( L"{ " );

			for ( uint32_t i = 0; i < ins.cases; i++ ) {

				put_decimal ( out, ins.case_key ( i ) );
				out.put ( L": " );
				put_label ( out, ins, ins.case_target ( i ), names );
				out.put ( L", " );

			}

			out.put ( L"default: " );
			put_label ( out, ins, ins.fallback_target ( ), names );
			out.put ( L" }" );

			break;

		default:
			break;

	}

}

void jvm::format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver* names ) {

	text_line line = { out, room, 0 };

	if ( room > 0 )
		out [ 0 ] = 0;

	if ( !ins.valid ( ) ) {

		line.put ( L"(bad)" );

		return;

	}

	line.put ( ins.name );

	if ( ins.kind == operand::NONE )
		return;

	line.put ( L' ' );
	put_operand ( line, ins, names );

}
