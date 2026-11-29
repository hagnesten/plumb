#include "mips/printer/printer.h"

void mips::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void mips::put_hex ( text_line& out, uint64_t value ) {

	static const wchar_t digits [ ] = L"0123456789abcdef";
	wchar_t reverse [ 20 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = digits [ value & 15 ];
		value >>= 4;

	} while ( value );

	out.put ( L"0x" );

	while ( count )
		out.put ( reverse [ --count ] );

}

void mips::put_immediate ( text_line& out, int64_t value ) {

	if ( value < 0 ) {

		out.put ( L'-' );
		put_hex ( out, 0 - static_cast < uint64_t > ( value ) );

		return;

	}

	put_hex ( out, static_cast < uint64_t > ( value ) );

}

void mips::put_register ( text_line& out, uint32_t number ) {

	out.put ( L'$' );

	switch ( number & 31 ) {

		case 0:
			out.put ( L"zero" );

			break;

		case 28:
			out.put ( L"gp" );

			break;

		case 29:
			out.put ( L"sp" );

			break;

		case 30:
			out.put ( L"fp" );

			break;

		case 31:
			out.put ( L"ra" );

			break;

		default:
			put_decimal ( out, number & 31 );

			break;

	}

}

void mips::put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context ) {

	switch ( item.type ) {

		case kind::REG:
			put_register ( out, item.reg );

			break;

		case kind::FREG:
			out.put ( L"$f" );
			put_decimal ( out, item.reg );

			break;

		case kind::CREG:
			out.put ( L'$' );
			put_decimal ( out, item.reg );

			break;

		case kind::FCC:
			out.put ( L"$fcc" );
			put_decimal ( out, item.reg );

			break;

		case kind::IMM:
			put_immediate ( out, item.value );

			break;

		case kind::MEM:
			put_immediate ( out, item.value );
			out.put ( L'(' );
			put_register ( out, item.reg );
			out.put ( L')' );

			break;

		case kind::INDEX:
			put_register ( out, item.index );
			out.put ( L'(' );
			put_register ( out, item.reg );
			out.put ( L')' );

			break;

		case kind::LABEL: {

			wchar_t text [ 160 ];
			uint64_t address = static_cast < uint64_t > ( item.value );

			if ( name && name ( context, address, text, 160 ) )
				out.put ( text );
			else
				put_hex ( out, address );

			break;

		}

		case kind::NAME:
			out.put ( item.text );

			break;

		default:
			break;

	}

}

void mips::format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name, void* context ) {

	if ( !out || room <= 0 )
		return;

	text_line line = { out, room, 0 };

	out [ 0 ] = 0;

	if ( !ins.valid ( ) ) {

		line.put ( L"(bad)" );

		return;

	}

	line.put ( ins.name );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		line.put ( i ? L", " : L" " );
		put_operand ( line, ins, ins.operands [ i ], name, context );

	}

}
