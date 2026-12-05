#include "cpus/m68k/assembly/assembly.h"
#include "cpus/m68k/hooks/hooks.h"

bool cpus::m68k::register_mask ( const char* text, int32_t length, uint32_t& mask ) {

	mask = 0;

	int32_t i = 0;

	while ( i < length ) {

		char name [ 3 ] = { };

		if ( i + 1 >= length )
			return false;

		name [ 0 ] = text [ i ];
		name [ 1 ] = text [ i + 1 ];

		int32_t first = register_of ( name );

		if ( first < 0 || ( name [ 0 ] == 's' && name [ 1 ] != 'p' ) )
			return false;

		i += 2;

		int32_t last = first;

		if ( i < length && text [ i ] == '-' ) {

			if ( i + 2 >= length + 1 )
				return false;

			name [ 0 ] = text [ i + 1 ];
			name [ 1 ] = text [ i + 2 ];
			last = register_of ( name );

			if ( last < first )
				return false;

			i += 3;

		}

		for ( int32_t r = first; r <= last; r++ )
			mask |= 1u << r;

		if ( i < length ) {

			if ( text [ i ] != '/' )
				return false;

			i++;

		}

	}

	return mask != 0;

}

bool cpus::m68k::parse_number ( const char* text, int32_t length, int64_t& value ) {

	int32_t i = 0;
	bool negative = false;

	if ( i < length && text [ i ] == '-' ) {

		negative = true;
		i++;

	}

	if ( i >= length )
		return false;

	uint64_t number = 0;

	if ( i + 1 < length && text [ i ] == '0' && text [ i + 1 ] == 'x' ) {

		i += 2;

		if ( i >= length )
			return false;

		for ( ; i < length; i++ ) {

			char c = text [ i ];
			int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : ( c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1 ) );

			if ( digit < 0 )
				return false;

			number = ( number << 4 ) | static_cast < uint64_t > ( digit );

		}

	} else {

		for ( ; i < length; i++ ) {

			if ( text [ i ] < '0' || text [ i ] > '9' )
				return false;

			number = number * 10 + static_cast < uint64_t > ( text [ i ] - '0' );

		}

	}

	value = negative ? -static_cast < int64_t > ( number ) : static_cast < int64_t > ( number );

	return true;

}

bool cpus::m68k::parse_index ( const char* text, int32_t length, index_spec& out ) {

	if ( length < 4 )
		return false;

	char name [ 3 ] = { text [ 0 ], text [ 1 ], 0 };
	int32_t reg = register_of ( name );

	if ( reg < 0 || text [ 2 ] != '.' || ( text [ 3 ] != 'w' && text [ 3 ] != 'l' ) )
		return false;

	out.reg = reg;
	out.wide = text [ 3 ] == 'l';
	out.scale = 0;

	if ( length == 4 )
		return true;

	if ( length != 6 || text [ 4 ] != '*' )
		return false;

	switch ( text [ 5 ] ) {

		case '1': out.scale = 0; return true;
		case '2': out.scale = 1; return true;
		case '4': out.scale = 2; return true;
		case '8': out.scale = 3; return true;
		default: return false;

	}

}

bool cpus::m68k::encode_complex ( const char* text, int32_t length, complex_ea& out ) {

	const char* items [ 8 ];
	int32_t sizes [ 8 ];
	bool inside [ 8 ];
	int32_t count = 0;
	bool indirect = false;
	int32_t start = 0;
	bool bracket = false;

	for ( int32_t i = 0; i <= length; i++ ) {

		char c = i < length ? text [ i ] : ',';

		if ( c == '[' ) {

			if ( indirect || i != start )
				return false;

			indirect = true;
			bracket = true;
			start = i + 1;

			continue;

		}

		if ( c == ']' || c == ',' ) {

			if ( i > start ) {

				if ( count >= 8 )
					return false;

				items [ count ] = text + start;
				sizes [ count ] = i - start;
				inside [ count ] = bracket;
				count++;

			}

			if ( c == ']' ) {

				bracket = false;

				if ( i + 1 < length && text [ i + 1 ] == ',' )
					i++;

			}

			start = i + 1;

		}

	}

	bool has_base = false;
	bool pc = false;
	int32_t base = 0;
	bool has_index = false;
	bool index_inside = false;
	index_spec index;
	bool has_bd = false;
	int64_t bd = 0;
	bool has_od = false;
	int64_t od = 0;

	for ( int32_t k = 0; k < count; k++ ) {

		const char* item = items [ k ];
		int32_t size = sizes [ k ];
		index_spec spec;
		int64_t number = 0;

		if ( size == 2 && ( ( item [ 0 ] == 'a' && item [ 1 ] >= '0' && item [ 1 ] <= '7' ) || ( item [ 0 ] == 's' && item [ 1 ] == 'p' ) ) && !has_base && !has_index ) {

			has_base = true;
			base = item [ 0 ] == 's' ? 7 : item [ 1 ] - '0';

		} else if ( size == 2 && item [ 0 ] == 'p' && item [ 1 ] == 'c' && !has_base ) {

			has_base = true;
			pc = true;

		} else if ( parse_index ( item, size, spec ) && !has_index ) {

			has_index = true;
			index = spec;
			index_inside = inside [ k ];

		} else if ( parse_number ( item, size, number ) ) {

			if ( indirect && !inside [ k ] ) {

				if ( has_od )
					return false;

				has_od = true;
				od = number;

			} else {

				if ( has_bd || has_base || has_index )
					return false;

				has_bd = true;
				bd = number;

			}

		} else
			return false;

	}

	if ( pc )
		return false;

	out = complex_ea ( );
	out.mode = 6;
	out.reg = has_base ? base : 0;

	auto put16 = [ & ] ( int64_t value ) {

		out.words [ out.length++ ] = static_cast < uint8_t > ( value >> 8 );
		out.words [ out.length++ ] = static_cast < uint8_t > ( value );

	};

	uint32_t index_bits = has_index ? ( ( static_cast < uint32_t > ( index.reg ) << 12 ) | ( index.wide ? 0x800u : 0u ) | ( static_cast < uint32_t > ( index.scale ) << 9 ) ) : 0;

	if ( !indirect && has_base && has_index && has_bd && bd >= -128 && bd <= 127 ) {

		put16 ( index_bits | ( static_cast < uint32_t > ( bd ) & 0xFF ) );

		return true;

	}

	uint32_t bd_size = !has_bd ? 1 : ( bd >= -32768 && bd <= 32767 ? 2 : 3 );
	uint32_t od_size = !has_od ? 1 : ( od >= -32768 && od <= 32767 ? 2 : 3 );
	uint32_t selector = 0;

	if ( indirect ) {

		if ( has_index && !index_inside )
			selector = 4 + od_size;
		else
			selector = od_size;

	}

	uint32_t word = index_bits | 0x100 | ( has_base ? 0 : 0x80 ) | ( has_index ? 0 : 0x40 ) | ( bd_size << 4 ) | selector;

	put16 ( word );

	if ( bd_size == 2 )
		put16 ( bd );
	else if ( bd_size == 3 ) {

		put16 ( bd >> 16 );
		put16 ( bd );

	}

	if ( indirect && od_size == 2 )
		put16 ( od );
	else if ( indirect && od_size == 3 ) {

		put16 ( od >> 16 );
		put16 ( od );

	}

	return true;

}

bool cpus::m68k::find_complex ( const char* text, int32_t& start, int32_t& length ) {

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( text [ i ] != '(' )
			continue;

		int32_t depth = 0;
		bool special = false;
		int32_t commas = 0;
		int32_t j = i;

		for ( ; text [ j ]; j++ ) {

			char c = text [ j ];

			if ( c == '(' )
				depth++;
			else if ( c == ')' ) {

				if ( --depth == 0 )
					break;

			} else if ( c == '[' || c == '*' )
				special = true;
			else if ( c == ',' )
				commas++;
			else if ( c == '.' && ( text [ j + 1 ] == 'w' || text [ j + 1 ] == 'l' ) && commas >= 1 )
				special = true;

		}

		if ( !text [ j ] )
			return false;

		if ( special ) {

			start = i;
			length = j - i + 1;

			return true;

		}

		i = j;

	}

	return false;

}

bool cpus::m68k::complex_assemble ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out ) {

	int32_t start = 0;
	int32_t length = 0;
	complex_ea ea;

	if ( !find_complex ( text, start, length ) || !encode_complex ( text + start + 1, length - 2, ea ) )
		return false;

	const char* substitutes [ 3 ] = { "(0x1234,a0)", "(0x1234,a1)", "(a0)" };
	isa::assembled probes [ 3 ];

	for ( int32_t p = 0; p < 3; p++ ) {

		char probe [ 240 ];
		int32_t n = 0;

		for ( int32_t i = 0; i < start && n < 239; i++ )
			probe [ n++ ] = text [ i ];

		for ( const char* s = substitutes [ p ]; *s && n < 239; s++ )
			probe [ n++ ] = *s;

		for ( int32_t i = start + length; text [ i ] && n < 239; i++ )
			probe [ n++ ] = text [ i ];

		probe [ n ] = 0;

		if ( !isa::assemble ( cpu, probe, address, probes [ p ] ) || probes [ p ].length < 2 )
			return false;

	}

	if ( probes [ 0 ].length != probes [ 1 ].length || probes [ 2 ].length + 2 != probes [ 0 ].length )
		return false;

	uint32_t first = ( static_cast < uint32_t > ( probes [ 0 ].bytes [ 0 ] ) << 8 ) | probes [ 0 ].bytes [ 1 ];
	uint32_t reg_diff = first ^ ( ( static_cast < uint32_t > ( probes [ 1 ].bytes [ 0 ] ) << 8 ) | probes [ 1 ].bytes [ 1 ] );
	uint32_t mode_diff = first ^ ( ( static_cast < uint32_t > ( probes [ 2 ].bytes [ 0 ] ) << 8 ) | probes [ 2 ].bytes [ 1 ] );

	if ( !reg_diff || ( reg_diff & ( reg_diff - 1 ) ) || !mode_diff )
		return false;

	int32_t reg_bit = __builtin_ctz ( reg_diff );
	int32_t mode_bit = __builtin_ctz ( mode_diff );

	if ( ( mode_diff >> mode_bit ) != 7 )
		return false;

	int32_t extension = -1;

	for ( int32_t i = 2; i + 1 < probes [ 0 ].length; i += 2 ) {

		if ( probes [ 0 ].bytes [ i ] == 0x12 && probes [ 0 ].bytes [ i + 1 ] == 0x34 ) {

			extension = i;

			break;

		}

	}

	if ( extension < 0 || probes [ 0 ].length - 2 + ea.length > static_cast < int32_t > ( sizeof ( out.bytes ) ) )
		return false;

	first &= ~( ( 7u << reg_bit ) | ( 7u << mode_bit ) );
	first |= ( static_cast < uint32_t > ( ea.reg ) << reg_bit ) | ( static_cast < uint32_t > ( ea.mode ) << mode_bit );

	out = isa::assembled ( );
	out.bytes [ 0 ] = static_cast < uint8_t > ( first >> 8 );
	out.bytes [ 1 ] = static_cast < uint8_t > ( first );

	int32_t n = 2;

	for ( int32_t i = 2; i < extension; i++ )
		out.bytes [ n++ ] = probes [ 0 ].bytes [ i ];

	for ( int32_t i = 0; i < ea.length; i++ )
		out.bytes [ n++ ] = ea.words [ i ];

	for ( int32_t i = extension + 2; i < probes [ 0 ].length; i++ )
		out.bytes [ n++ ] = probes [ 0 ].bytes [ i ];

	out.length = n;

	return true;

}

bool cpus::m68k::special_assemble ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out ) {

	if ( complex_assemble ( cpu, text, address, out ) )
		return true;

	const char* at = text;

	while ( *at == ' ' )
		at++;

	if ( at [ 0 ] != 'm' || at [ 1 ] != 'o' || at [ 2 ] != 'v' || at [ 3 ] != 'e' || at [ 4 ] != 'm' || at [ 5 ] != '.' )
		return false;

	bool wide = at [ 6 ] == 'l';

	if ( ( at [ 6 ] != 'l' && at [ 6 ] != 'w' ) || at [ 7 ] != ' ' )
		return false;

	at += 8;

	while ( *at == ' ' )
		at++;

	int32_t split = -1;
	int32_t depth = 0;

	for ( int32_t i = 0; at [ i ]; i++ ) {

		if ( at [ i ] == '(' || at [ i ] == '[' )
			depth++;
		else if ( at [ i ] == ')' || at [ i ] == ']' )
			depth--;
		else if ( at [ i ] == ',' && !depth ) {

			split = i;

			break;

		}

	}

	if ( split <= 0 )
		return false;

	const char* second = at + split + 1;

	while ( *second == ' ' )
		second++;

	int32_t second_length = 0;

	while ( second [ second_length ] )
		second_length++;

	while ( second_length && second [ second_length - 1 ] == ' ' )
		second_length--;

	uint32_t mask = 0;
	bool to_memory = register_mask ( at, split, mask );
	const char* ea = to_memory ? second : at;
	int32_t ea_length = to_memory ? second_length : split;

	if ( !to_memory && !register_mask ( second, second_length, mask ) )
		return false;

	char probe [ 200 ] = "tst.w ";
	int32_t n = 6;

	for ( int32_t i = 0; i < ea_length && n < 199; i++ )
		probe [ n++ ] = ea [ i ];

	probe [ n ] = 0;

	if ( ea [ 0 ] == '-' && ea [ 1 ] == '(' ) {

		uint32_t reversed = 0;

		for ( int32_t r = 0; r < 16; r++ ) {

			if ( ( mask >> r ) & 1 )
				reversed |= 1u << ( 15 - r );

		}

		mask = reversed;

	}

	isa::assembled made;
	isa::description plain = cpu;

	plain.special = nullptr;

	if ( !isa::assemble ( plain, probe, address + 2, made ) || made.length < 2 || made.length + 2 > static_cast < int32_t > ( sizeof ( out.bytes ) ) )
		return false;

	uint32_t word = 0x4880 | ( to_memory ? 0 : 0x0400 ) | ( wide ? 0x40 : 0 ) | ( made.bytes [ 1 ] & 0x3F );

	out = isa::assembled ( );
	out.bytes [ 0 ] = static_cast < uint8_t > ( word >> 8 );
	out.bytes [ 1 ] = static_cast < uint8_t > ( word );
	out.bytes [ 2 ] = static_cast < uint8_t > ( mask >> 8 );
	out.bytes [ 3 ] = static_cast < uint8_t > ( mask );

	for ( int32_t i = 2; i < made.length; i++ )
		out.bytes [ i + 2 ] = made.bytes [ i ];

	out.length = made.length + 2;

	return true;

}