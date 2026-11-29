#include "cil/printer/printer.h"
#include "base/reals/reals.h"

void cil::put_decimal ( text_line& out, int64_t value ) {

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

void cil::put_hex ( text_line& out, uint64_t value, int32_t digits ) {

	wchar_t text [ 16 ];
	int32_t count = 0;

	do {

		uint32_t nibble = static_cast < uint32_t > ( value & 0xF );

		text [ count++ ] = static_cast < wchar_t > ( nibble < 10 ? L'0' + nibble : L'a' + nibble - 10 );
		value >>= 4;

	} while ( value && count < 16 );

	while ( count < digits && count < 16 )
		text [ count++ ] = L'0';

	while ( count )
		out.put ( text [ --count ] );

}

void cil::put_label ( text_line& out, uint64_t target, uint64_t origin, resolver* names ) {

	wchar_t name [ 200 ];

	if ( names && names->label ( target, name, 200 ) ) {

		out.put ( name );

		return;

	}

	out.put ( L"IL_" );
	put_hex ( out, target - origin, 4 );

}

void cil::put_operand ( text_line& out, const instruction& ins, uint64_t origin, resolver* names ) {

	switch ( ins.kind ) {

		case operand::BRANCH8:
		case operand::BRANCH32:
			put_label ( out, ins.target ( ), origin, names );
			break;

		case operand::SWITCH:

			out.put ( L'(' );

			for ( uint32_t i = 0; i < ins.cases; i++ ) {

				if ( i )
					out.put ( L", " );

				put_label ( out, ins.case_target ( i ), origin, names );

			}

			out.put ( L')' );

			break;

		case operand::INT8:
		case operand::UINT8:
		case operand::VAR8:
		case operand::VAR16:
			put_decimal ( out, ins.value );
			break;

		case operand::INT32:

			if ( ins.value > -256 && ins.value < 256 )
				put_decimal ( out, ins.value );
			else {

				out.put ( L"0x" );
				put_hex ( out, static_cast < uint32_t > ( ins.value ), 1 );

			}

			break;

		case operand::INT64:
			out.put ( L"0x" );
			put_hex ( out, static_cast < uint64_t > ( ins.value ), 1 );
			break;

		case operand::REAL4:
		case operand::REAL8: {

			wchar_t text [ 48 ];

			base::real_text ( ins.real, ins.kind == operand::REAL4, text, 48 );
			out.put ( text );

			break;

		}

		case operand::METHOD:
		case operand::FIELD:
		case operand::TYPE:
		case operand::TOKEN:
		case operand::STRING:
		case operand::SIGNATURE: {

			wchar_t text [ 400 ];

			if ( names && names->token ( ins, text, 400 ) ) {

				out.put ( text );

				break;

			}

			out.put ( L"0x" );
			put_hex ( out, ins.token, 8 );

			break;

		}

		default:
			break;

	}

}

void cil::format_text ( const instruction& ins, wchar_t* out, int32_t room, uint64_t origin, resolver* names ) {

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
	put_operand ( line, ins, origin, names );

}
