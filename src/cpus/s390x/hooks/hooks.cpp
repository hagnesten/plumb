#include "cpus/s390x/hooks/hooks.h"
#include "isa/words/words.h"
#include "cpus/s390x/table/table.h"

bool cpus::s390x::relative_letter ( const isa::instruction& ins, char& letter ) {

	for ( int32_t i = 0; ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] == '%' && ins.syntax [ i + 1 ] == 'h' && ins.syntax [ i + 2 ] == '9' ) {

			letter = ins.syntax [ i + 3 ];

			return true;

		}

	}

	return false;

}

uint64_t cpus::s390x::relative_target ( const isa::instruction& ins, char letter ) {

	int64_t raw = 0;
	int32_t width = 0;

	if ( !isa::field ( ins, letter, raw, width ) )
		return 0;

	return ins.address + static_cast < uint64_t > ( isa::sign_extend ( raw, width ) * 2 );

}

bool cpus::s390x::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	char letter = 0;

	if ( !relative_letter ( out, letter ) )
		return true;

	if ( out.control != isa::flow::NONE )
		isa::aim ( out, relative_target ( out, letter ) );

	return true;

}

char cpus::s390x::relative_letter_for ( const isa::instruction& ins, int64_t value ) {

	char first = 0;

	for ( int32_t i = 0; ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] != '%' || ins.syntax [ i + 1 ] != 'h' || ins.syntax [ i + 2 ] != '9' )
			continue;

		char letter = ins.syntax [ i + 3 ];
		int64_t raw = 0;
		int32_t width = 0;

		if ( !first )
			first = letter;

		if ( isa::field ( ins, letter, raw, width ) && raw == value )
			return letter;

	}

	return first;

}

bool cpus::s390x::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	if ( variant == 9 ) {

		char letter = relative_letter_for ( ins, value );

		if ( !letter )
			return false;

		isa::put_hex ( out, relative_target ( ins, letter ) );

		return true;

	}

	if ( variant == 7 ) {

		isa::put_decimal ( out, static_cast < uint64_t > ( value ) << 2 );

		return true;

	}

	if ( variant == 3 || variant == 6 ) {

		int64_t base = 0;
		int64_t index = 0;
		int32_t width = 0;

		isa::field ( ins, 'b', base, width );
		isa::field ( ins, variant == 3 ? 'v' : 'x', index, width );
		isa::put_signed ( out, value, false, true );
		out.put ( L'(' );

		if ( variant == 3 )
			out.put ( vector_registers [ index & 31 ] );
		else
			out.put ( registers [ index & 15 ] );

		if ( variant == 3 || base ) {

			out.put ( L',' );

			if ( base )
				out.put ( registers [ base & 15 ] );
			else
				out.put ( L'0' );

		}

		out.put ( L')' );

		return true;

	}

	bool second = ( variant & 8 ) != 0;
	int64_t displacement = value;
	int64_t high = 0;
	int64_t index = 0;
	int64_t base = 0;
	int64_t length = 0;
	int32_t width = 0;

	if ( ( variant & 4 ) && isa::field ( ins, second ? 'v' : 'u', high, width ) )
		displacement = isa::sign_extend ( ( high << 12 ) | ( value & 0xFFF ), 20 );

	isa::field ( ins, second ? 'g' : 'b', base, width );

	if ( variant & 1 )
		isa::field ( ins, second ? 'y' : 'x', index, width );

	if ( variant & 2 )
		isa::field ( ins, second ? 'm' : 'l', length, width );

	isa::put_signed ( out, displacement, false, true );

	if ( variant & 2 ) {

		out.put ( L'(' );
		isa::put_decimal ( out, static_cast < uint64_t > ( length + 1 ) );

		if ( base ) {

			out.put ( L',' );
			out.put ( registers [ base & 15 ] );

		}

		out.put ( L')' );

		return true;

	}

	if ( base ) {

		out.put ( L'(' );

		if ( index ) {

			out.put ( registers [ index & 15 ] );
			out.put ( L',' );

		}

		out.put ( registers [ base & 15 ] );
		out.put ( L')' );

	} else if ( index ) {

		out.put ( L'(' );
		out.put ( registers [ index & 15 ] );
		out.put ( L')' );

	}

	return true;

}

void cpus::s390x::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t first = ins.units [ 0 ];
	int32_t r1 = static_cast < int32_t > ( ( first >> 4 ) & 15 );

	if ( ( first & 0xFF0F ) == 0xC000 ) {

		char letter = 0;

		if ( relative_letter ( ins, letter ) ) {

			uint64_t target = relative_target ( ins, letter );

			isa::hold ( state, r1, target );
			isa::refer ( out, target, false );

		}

		return;

	}

	if ( ins.control == isa::flow::CALL ) {

		for ( int32_t r = 0; r < 6; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 14 );

		return;

	}

	if ( switch_step ( ins, state, out ) )
		return;

	if ( ins.control == isa::flow::NONE && !ins.writes && ins.length >= 2 ) {

		int32_t target = r1;

		if ( ( first >> 8 ) < 0x40 && ( first >> 8 ) != 0x07 )
			target = static_cast < int32_t > ( ( first >> 4 ) & 15 );
		else if ( ( first >> 8 ) == 0xB9 || ( first >> 8 ) == 0xB3 || ( first >> 8 ) == 0xB2 )
			target = static_cast < int32_t > ( ( ins.units [ 1 ] >> 4 ) & 15 );

		isa::forget ( state, target );

	}

}

bool cpus::s390x::switch_step ( const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	bool wide = isa::named ( ins, "lg" );
	bool relative = isa::named ( ins, "lgf" );
	bool adds = isa::named ( ins, "agr" );
	bool jumps = isa::named ( ins, "br" );

	if ( !wide && !relative && !adds && !jumps )
		return false;

	char text [ 160 ];

	isa::instruction_text ( ins, text, 160 );

	const char* at = text;

	while ( *at && *at != ' ' )
		at++;

	while ( *at == ' ' )
		at++;

	int32_t first = isa::take_reg ( at, "%r", 16 );

	if ( first < 0 )
		return false;

	if ( jumps ) {

		if ( state.form [ first ] == isa::held::ENTRY ) {

			isa::table_at ( out, state.where [ first ], state.size [ first ], 0, isa::POINTER_TABLE );

			if ( state.value [ first ] ) {

				out.anchor = state.value [ first ];
				out.sign = true;

			}

		}

		return true;

	}

	if ( !isa::take_text ( at, ", " ) ) {

		isa::forget ( state, first );

		return true;

	}

	if ( adds ) {

		int32_t second = isa::take_reg ( at, "%r", 16 );
		uint64_t anchor = 0;

		if ( second >= 0 && state.form [ first ] == isa::held::ENTRY && state.value [ first ] && isa::holding ( state, second, anchor ) && anchor == state.value [ first ] )
			return true;

		if ( second >= 0 && state.form [ second ] == isa::held::ENTRY && state.value [ second ] && isa::holding ( state, first, anchor ) && anchor == state.value [ second ] ) {

			uint64_t where = state.where [ second ];
			uint8_t size = state.size [ second ];

			isa::entry_of ( state, first, where, size );
			state.value [ first ] = anchor;

			return true;

		}

		isa::forget ( state, first );

		return true;

	}

	int64_t displacement = 0;
	int32_t index = -1;
	int32_t base = -1;
	uint64_t table = 0;

	if ( isa::take_value ( at, displacement ) && isa::take_text ( at, "(" ) && ( index = isa::take_reg ( at, "%r", 16 ) ) >= 0 && isa::take_text ( at, "," ) && ( base = isa::take_reg ( at, "%r", 16 ) ) >= 0 && ( isa::holding ( state, base, table ) || isa::holding ( state, index, table ) ) ) {

		table += static_cast < uint64_t > ( displacement );
		isa::entry_of ( state, first, table, relative ? 4 : 8 );
		state.value [ first ] = relative ? table : 0;

		return true;

	}

	isa::forget ( state, first );

	return true;

}

bool cpus::s390x::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 6 && bytes [ 0 ] == 0xEB && bytes [ 5 ] == 0x24 && ( bytes [ 2 ] >> 4 ) == 15;

}

int32_t cpus::s390x::split_operands ( const char* text, int32_t* starts, int32_t* ends, int32_t room ) {

	int32_t count = 0;
	int32_t depth = 0;
	int32_t piece = 0;

	for ( int32_t i = 0; ; i++ ) {

		char c = text [ i ];

		if ( c == '(' )
			depth++;
		else if ( c == ')' )
			depth--;

		if ( c && ( c != ',' || depth > 0 ) )
			continue;

		int32_t from = piece;
		int32_t to = i;

		while ( from < to && text [ from ] == ' ' )
			from++;

		while ( to > from && text [ to - 1 ] == ' ' )
			to--;

		if ( to > from ) {

			if ( count >= room )
				return -1;

			starts [ count ] = from;
			ends [ count ] = to;
			count++;

		}

		if ( !c )
			break;

		piece = i + 1;

	}

	return count;

}

int32_t cpus::s390x::named_register ( const char* text, int32_t length, char prefix, int32_t& at ) {

	if ( at + 2 > length || text [ at ] != '%' || text [ at + 1 ] != prefix )
		return -1;

	int32_t inner = at + 2;
	int64_t number = -1;

	if ( !isa::parse_assembly_number ( text, inner, number ) || number < 0 || number > 31 )
		return -1;

	at = inner;

	return static_cast < int32_t > ( number );

}

bool cpus::s390x::bind_special ( isa::assembly_state& state, const isa::placeholder& item, const char* text, int32_t length ) {

	int32_t at = 0;
	int64_t displacement = 0;

	if ( item.variant == 7 ) {

		return isa::parse_assembly_number ( text, at, displacement ) && at == length && displacement >= 0 && !( displacement & 3 ) && isa::bind_field ( state, item.letter, displacement >> 2 );

	}

	if ( !isa::parse_assembly_number ( text, at, displacement ) )
		displacement = 0;

	if ( displacement < 0 || displacement > 0xFFF || at >= length || text [ at ] != '(' )
		return false;

	at++;

	int32_t index = named_register ( text, length, item.variant == 3 ? 'v' : 'r', at );
	int32_t base = 0;

	if ( index < 0 || ( item.variant == 6 && index > 15 ) )
		return false;

	if ( at < length && text [ at ] == ',' ) {

		at++;

		if ( at < length && text [ at ] == '0' )
			at++;
		else if ( ( base = named_register ( text, length, 'r', at ) ) < 0 || base > 15 )
			return false;

	} else if ( item.variant == 3 )
		return false;

	if ( at != length - 1 || text [ at ] != ')' )
		return false;

	int64_t slot = item.variant == 3 ? ( index & 15 ) * 2 + ( index >> 4 ) : index;

	return isa::bind_field ( state, item.letter, displacement ) && isa::bind_field ( state, 'b', base ) && isa::bind_field ( state, item.variant == 3 ? 'v' : 'x', slot );

}

bool cpus::s390x::bind_address ( isa::assembly_state& state, const isa::placeholder& item, const char* text, int32_t length ) {

	if ( item.variant == 3 || item.variant == 6 || item.variant == 7 )
		return bind_special ( state, item, text, length );

	bool second = ( item.variant & 8 ) != 0;
	int32_t at = 0;
	int64_t displacement = 0;
	int64_t first = -1;
	int64_t last = -1;
	bool first_register = false;

	if ( !isa::parse_assembly_number ( text, at, displacement ) )
		displacement = 0;

	if ( at < length && text [ at ] == '(' ) {

		int32_t close = at + 1;

		while ( close < length && text [ close ] != ')' )
			close++;

		if ( close != length - 1 )
			return false;

		int32_t cursor = at + 1;

		for ( int32_t part = 0; part < 2 && cursor < close; part++ ) {

			int64_t number = -1;
			bool named = false;

			if ( text [ cursor ] == '%' && text [ cursor + 1 ] == 'r' ) {

				int32_t inner = cursor + 2;

				if ( !isa::parse_assembly_number ( text, inner, number ) )
					return false;

				named = true;
				cursor = inner;

			} else if ( !isa::parse_assembly_number ( text, cursor, number ) )
				return false;

			if ( part == 0 ) {

				first = number;
				first_register = named;

			} else
				last = number;

			if ( cursor < close && text [ cursor ] == ',' )
				cursor++;

		}

		if ( cursor != close )
			return false;

	} else if ( at != length )
		return false;

	int64_t index = 0;
	int64_t base = 0;
	int64_t span = 0;

	if ( item.variant & 2 ) {

		if ( first < 1 || first_register )
			return false;

		span = first - 1;
		base = last < 0 ? 0 : last;

	} else if ( last >= 0 ) {

		if ( !( item.variant & 1 ) )
			return false;

		index = first;
		base = last;

	} else
		base = first < 0 ? 0 : first;

	if ( item.variant & 4 ) {

		if ( displacement < -524288 || displacement > 524287 )
			return false;

		if ( !isa::bind_field ( state, second ? 'v' : 'u', ( displacement >> 12 ) & 0xFF ) )
			return false;

	} else if ( displacement < 0 || displacement > 0xFFF )
		return false;

	if ( !isa::bind_field ( state, item.letter, displacement & 0xFFF ) || !isa::bind_field ( state, second ? 'g' : 'b', base ) )
		return false;

	if ( ( item.variant & 1 ) && !isa::bind_field ( state, second ? 'y' : 'x', index ) )
		return false;

	if ( ( item.variant & 2 ) && !isa::bind_field ( state, second ? 'm' : 'l', span ) )
		return false;

	return true;

}

bool cpus::s390x::special ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out ) {

	int32_t name_end = 0;

	while ( text [ name_end ] == ' ' )
		name_end++;

	int32_t name_start = name_end;

	while ( text [ name_end ] && text [ name_end ] != ' ' )
		name_end++;

	int32_t name_length = name_end - name_start;
	const char* operands = text + name_end;
	int32_t starts [ 8 ];
	int32_t ends [ 8 ];
	int32_t count = split_operands ( operands, starts, ends, 8 );

	if ( name_length <= 0 || count < 0 )
		return false;

	for ( int32_t row = 0; row < cpu.count; row++ ) {

		const isa::entry& item = cpu.entries [ row ];
		bool hooked = false;
		int32_t n = 0;

		if ( !item.name || !item.syntax )
			continue;

		while ( n < name_length && item.name [ n ] && item.name [ n ] == text [ name_start + n ] )
			n++;

		if ( n != name_length || item.name [ n ] )
			continue;

		for ( int32_t i = 0; item.syntax [ i ]; i++ ) {

			if ( item.syntax [ i ] == '%' && item.syntax [ i + 1 ] == 'h' && item.syntax [ i + 2 ] >= '0' && item.syntax [ i + 2 ] <= '8' )
				hooked = true;

		}

		int32_t template_starts [ 8 ];
		int32_t template_ends [ 8 ];

		if ( !hooked || split_operands ( item.syntax, template_starts, template_ends, 8 ) != count )
			continue;

		isa::assembly_state state;
		bool fits = true;

		state.cpu = &cpu;
		state.form = &cpu.cache->entries [ row ];
		state.row = row;
		state.address = address;
		state.next = address + static_cast < uint64_t > ( state.form->units * isa::unit_bytes ( cpu ) );

		for ( int32_t k = 0; k < count && fits; k++ ) {

			isa::placeholder slot;

			if ( !isa::scan_placeholder ( item.syntax, template_starts [ k ], slot ) || slot.end != template_ends [ k ] ) {

				fits = false;

				break;

			}

			const char* piece = operands + starts [ k ];
			int32_t length = ends [ k ] - starts [ k ];

			if ( slot.style == 'h' ) {

				fits = bind_address ( state, slot, piece, length );

				continue;

			}

			if ( isa::table_style ( slot.style ) ) {

				const char* const* names = cpu.tables [ slot.style - 'A' ].names;
				int32_t found = -1;

				for ( int32_t r = 0; r < cpu.tables [ slot.style - 'A' ].count && found < 0; r++ ) {

					const char* candidate = names [ r ];
					int32_t c = 0;

					while ( candidate && c < length && candidate [ c ] == piece [ c ] )
						c++;

					if ( candidate && c == length && !candidate [ c ] )
						found = r;

				}

				fits = found >= 0 && isa::bind_field ( state, slot.letter, found );

				continue;

			}

			int32_t at = 0;
			int64_t value = 0;

			fits = isa::parse_assembly_number ( piece, at, value ) && at == length && isa::bind_placeholder ( state, slot, value );

		}

		if ( !fits )
			continue;

		uint32_t units [ isa::entry_units ] = { };

		for ( int32_t u = 0; u < state.form->units; u++ )
			units [ u ] = state.form->match [ u ];

		for ( int32_t slot = 0; slot < state.form->field_count; slot++ ) {

			if ( state.bound [ slot ] )
				isa::place_field ( cpu, *state.form, slot, static_cast < uint64_t > ( state.values [ slot ] ), units );

		}

		if ( isa::verify_assembly ( state, row, units, out ) )
			return true;

	}

	return false;

}