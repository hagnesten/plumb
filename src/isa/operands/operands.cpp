#include "isa/operands/operands.h"

bool isa::table_style ( char style ) {

	return style >= 'A' && style <= 'Z';

}

bool isa::label_style ( char style ) {

	return style == 'j' || style == 'k' || style == 'g';

}

bool isa::known_style ( char style ) {

	if ( table_style ( style ) )
		return true;

	for ( const char* at = "xusoqijkgmwh"; *at; at++ ) {

		if ( *at == style )
			return true;

	}

	return false;

}

bool isa::scan_placeholder ( const char* text, int32_t at, placeholder& out ) {

	if ( !text || text [ at ] != '%' )
		return false;

	int32_t i = at + 1;
	char style = text [ i ];

	if ( !known_style ( style ) )
		return false;

	i++;

	int32_t number = 0;
	bool digits = false;

	while ( text [ i ] >= '0' && text [ i ] <= '9' ) {

		number = number * 10 + ( text [ i ] - '0' );
		digits = true;
		i++;

	}

	uint64_t merge = 0;

	if ( text [ i ] == '^' ) {

		i++;

		for ( ;; i++ ) {

			char c = text [ i ];

			if ( c >= '0' && c <= '9' )
				merge = ( merge << 4 ) | static_cast < uint64_t > ( c - '0' );
			else if ( c >= 'A' && c <= 'F' )
				merge = ( merge << 4 ) | static_cast < uint64_t > ( c - 'A' + 10 );
			else
				break;

		}

	}

	char letter = text [ i ];

	if ( letter < 'a' || letter > 'z' )
		return false;

	out.style = style;
	out.letter = letter;
	out.scale = digits && style != 'h' ? number : 1;
	out.variant = number;
	out.merge = merge;
	out.start = at;
	out.end = i + 1;

	return true;

}

bool isa::evaluate ( const instruction& ins, const placeholder& item, int64_t& value ) {

	int64_t raw = 0;
	int32_t width = 0;

	if ( !field ( ins, item.letter, raw, width ) )
		return false;

	int64_t scale = item.scale;

	switch ( item.style ) {

		case 's':
		case 'o':
		case 'q':
		case 'i':
			value = sign_extend ( raw, width ) * scale;
			return true;

		case 'j':
			value = static_cast < int64_t > ( wrap_target ( ins, ins.next ( ) + static_cast < uint64_t > ( sign_extend ( raw, width ) * scale ) ) );
			return true;

		case 'g': {

			uint64_t low = width >= 64 ? ~0ull : ( 1ull << width ) - 1;

			value = static_cast < int64_t > ( ( ins.next ( ) & ~low ) | ( static_cast < uint64_t > ( raw ) & low ) );

			return true;

		}

		case 'x':
		case 'u':
		case 'k':
		case 'm':
			value = static_cast < int64_t > ( static_cast < uint64_t > ( raw * scale ) | item.merge );
			return true;

		default:
			value = raw;
			return true;

	}

}

int32_t isa::operand_count ( const instruction& ins ) {

	if ( !ins.syntax [ 0 ] )
		return 0;

	int32_t count = 1;

	for ( int32_t i = 0; ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] == ',' && ins.syntax [ i + 1 ] == ' ' )
			count++;

	}

	return count;

}

bool isa::operand_span ( const instruction& ins, int32_t index, int32_t& start, int32_t& end ) {

	int32_t current = 0;

	start = 0;

	for ( int32_t i = 0; ; i++ ) {

		char c = ins.syntax [ i ];
		bool split = c == ',' && ins.syntax [ i + 1 ] == ' ';

		if ( !c || split ) {

			if ( current == index ) {

				end = i;

				return end > start || c;

			}

			if ( !c )
				return false;

			current++;
			start = i + 2;
			i++;

		}

	}

}

bool isa::names_valid ( const description& cpu, const instruction& ins, const char* text ) {

	for ( int32_t i = 0; text && text [ i ]; i++ ) {

		if ( text [ i ] != '%' )
			continue;

		placeholder item;

		if ( text [ i + 1 ] == '%' ) {

			i++;

			continue;

		}

		if ( !scan_placeholder ( text, i, item ) )
			return false;

		int64_t value = 0;

		if ( !evaluate ( ins, item, value ) )
			return false;

		if ( table_style ( item.style ) && !table_name ( cpu, item.style - 'A', value ) )
			return false;

		i = item.end - 1;

	}

	return true;

}

bool isa::render_name ( const description& cpu, instruction& ins, const char* text ) {

	char out [ name_room ] = { };
	int32_t length = 0;

	auto put = [ & ] ( char c ) {

		if ( length < name_room - 1 )
			out [ length++ ] = c;

	};

	for ( int32_t i = 0; text && text [ i ]; i++ ) {

		if ( text [ i ] != '%' ) {

			put ( text [ i ] );

			continue;

		}

		if ( text [ i + 1 ] == '%' ) {

			put ( '%' );
			i++;

			continue;

		}

		placeholder item;
		int64_t value = 0;

		if ( !scan_placeholder ( text, i, item ) || !evaluate ( ins, item, value ) )
			return false;

		if ( table_style ( item.style ) ) {

			const char* name = table_name ( cpu, item.style - 'A', value );

			if ( !name )
				return false;

			for ( int32_t k = 0; name [ k ]; k++ )
				put ( name [ k ] );

		} else {

			char reverse [ 24 ];
			int32_t count = 0;
			uint64_t number = static_cast < uint64_t > ( value );

			do {

				reverse [ count++ ] = static_cast < char > ( '0' + number % 10 );
				number /= 10;

			} while ( number && count < 24 );

			while ( count )
				put ( reverse [ --count ] );

		}

		i = item.end - 1;

	}

	out [ length ] = 0;
	set_text ( ins.name, name_room, out );

	return length > 0;

}

bool isa::first_placeholder ( const instruction& ins, const char* styles, int32_t from, int32_t to, placeholder& out ) {

	for ( int32_t i = from; i < to && ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] != '%' )
			continue;

		if ( ins.syntax [ i + 1 ] == '%' ) {

			i++;

			continue;

		}

		placeholder item;

		if ( !scan_placeholder ( ins.syntax, i, item ) )
			return false;

		for ( const char* s = styles; *s; s++ ) {

			if ( *s == item.style ) {

				out = item;

				return true;

			}

		}

		i = item.end - 1;

	}

	return false;

}