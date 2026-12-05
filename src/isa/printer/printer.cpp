#include "isa/printer/printer.h"

void isa::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void isa::put_hex ( text_line& out, uint64_t value ) {

	const wchar_t* digits = L"0123456789abcdef";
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

void isa::put_signed ( text_line& out, int64_t value, bool sign, bool hex ) {

	uint64_t magnitude = value < 0 ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );

	if ( value < 0 )
		out.put ( L'-' );
	else if ( sign )
		out.put ( L'+' );

	if ( hex )
		put_hex ( out, magnitude );
	else
		put_decimal ( out, magnitude );

}

void isa::put_placeholder ( text_line& out, const instruction& ins, const placeholder& item ) {

	int64_t value = 0;

	if ( !evaluate ( ins, item, value ) ) {

		out.put ( L'?' );

		return;

	}

	if ( table_style ( item.style ) ) {

		const char* name = ins.cpu ? table_name ( *ins.cpu, item.style - 'A', value ) : nullptr;

		out.put ( name ? name : "?" );

		return;

	}

	switch ( item.style ) {

		case 'u':
			put_decimal ( out, static_cast < uint64_t > ( value ) );
			break;

		case 's':
			put_signed ( out, value, false, true );
			break;

		case 'o':
			put_signed ( out, value, true, true );
			break;

		case 'q':

			if ( value )
				put_signed ( out, value, true, true );

			break;

		case 'i':
			put_signed ( out, value, false, false );
			break;

		case 'w': {

			int64_t raw = 0;
			int32_t width = 0;

			field ( ins, item.letter, raw, width );
			put_hex ( out, width >= 64 ? static_cast < uint64_t > ( raw ) : static_cast < uint64_t > ( raw ) & ( ( 1ull << width ) - 1 ) );

			break;

		}

		case 'h':

			if ( !ins.cpu || !ins.cpu->print || !ins.cpu->print ( *ins.cpu, ins, item.variant, value, out ) )
				put_hex ( out, static_cast < uint64_t > ( value ) );

			break;

		default:
			put_hex ( out, static_cast < uint64_t > ( value ) );
			break;

	}

}

void isa::put_template ( text_line& out, const instruction& ins, const char* text, int32_t start, int32_t end ) {

	for ( int32_t i = start; i < end && text [ i ]; i++ ) {

		if ( text [ i ] != '%' ) {

			out.put ( static_cast < wchar_t > ( text [ i ] ) );

			continue;

		}

		if ( text [ i + 1 ] == '%' ) {

			out.put ( L'%' );
			i++;

			continue;

		}

		placeholder item;

		if ( !scan_placeholder ( text, i, item ) ) {

			out.put ( L'%' );

			continue;

		}

		put_placeholder ( out, ins, item );
		i = item.end - 1;

	}

}

void isa::format_text ( const instruction& ins, wchar_t* out, int32_t room ) {

	text_line line = { out, room, 0 };

	if ( room > 0 )
		out [ 0 ] = 0;

	if ( !ins.valid ( ) ) {

		line.put ( L"(bad)" );

		return;

	}

	line.put ( ins.name );

	if ( !ins.syntax [ 0 ] )
		return;

	if ( !ins.cpu || !ins.cpu->algebraic )
		line.put ( L' ' );

	put_template ( line, ins, ins.syntax, 0, syntax_room );

}

int32_t isa::operand_text ( const instruction& ins, int32_t index, wchar_t* out, int32_t room, bool& label, uint64_t& target ) {

	text_line line = { out, room, 0 };
	int32_t start = 0;
	int32_t end = 0;

	label = false;
	target = 0;

	if ( room > 0 )
		out [ 0 ] = 0;

	if ( !operand_span ( ins, index, start, end ) )
		return 0;

	put_template ( line, ins, ins.syntax, start, end );

	placeholder item;
	int64_t value = 0;

	if ( first_placeholder ( ins, "jkgm", start, end, item ) && item.start == start && item.end == end && evaluate ( ins, item, value ) ) {

		label = true;
		target = static_cast < uint64_t > ( value ) + ( item.style == 'm' && ins.cpu ? ins.cpu->data_base : 0 );

	}

	return line.length;

}