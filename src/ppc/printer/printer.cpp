#include "ppc/printer/printer.h"

void ppc::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void ppc::put_hex ( text_line& out, uint64_t value ) {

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

void ppc::put_immediate ( text_line& out, int64_t value ) {

	if ( value < 0 ) {

		out.put ( L'-' );
		put_hex ( out, 0 - static_cast < uint64_t > ( value ) );

		return;

	}

	put_hex ( out, static_cast < uint64_t > ( value ) );

}

void ppc::put_register ( text_line& out, const wchar_t* prefix, uint32_t number ) {

	out.put ( prefix );
	put_decimal ( out, number );

}

void ppc::put_condition_bit ( text_line& out, uint32_t number ) {

	static const wchar_t* const names [ 4 ] = { L"lt", L"gt", L"eq", L"so" };
	uint32_t field = ( number >> 2 ) & 7;

	if ( field ) {

		out.put ( L"4*cr" );
		put_decimal ( out, field );
		out.put ( L'+' );

	}

	out.put ( names [ number & 3 ] );

}

void ppc::put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context ) {

	switch ( item.type ) {

		case kind::REG:
			put_register ( out, L"r", item.reg );
			break;

		case kind::RA0:

			if ( item.reg )
				put_register ( out, L"r", item.reg );
			else
				out.put ( L'0' );

			break;

		case kind::FREG:
			put_register ( out, L"f", item.reg );
			break;

		case kind::VREG:
			put_register ( out, L"v", item.reg );
			break;

		case kind::VSREG:
			put_register ( out, L"vs", item.reg );
			break;

		case kind::CRF:
			put_register ( out, L"cr", item.reg );
			break;

		case kind::ACC:
			put_register ( out, L"acc", item.reg );
			break;

		case kind::VSPAIR:
			put_register ( out, L"vsp", item.reg );
			break;

		case kind::CRB:
			put_condition_bit ( out, item.reg );
			break;

		case kind::IMM:
			put_immediate ( out, item.value );
			break;

		case kind::MEM:
			put_immediate ( out, item.value );
			out.put ( L'(' );

			if ( item.reg )
				put_register ( out, L"r", item.reg );
			else
				out.put ( L'0' );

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

void ppc::format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name, void* context ) {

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
