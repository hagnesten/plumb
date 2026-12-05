#include "isa/assembler/assembler.h"
#include "isa/matcher/matcher.h"
#include "isa/printer/printer.h"
#include "isa/search/search.h"

char isa::fold_char ( char c ) {

	return c >= 'A' && c <= 'Z' ? static_cast < char > ( c + 32 ) : c;

}

bool isa::word_char ( char c ) {

	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_' || c == '.';

}

int32_t isa::skip_spaces ( const char* text, int32_t at ) {

	while ( text [ at ] == ' ' || text [ at ] == '\t' )
		at++;

	return at;

}

bool isa::parse_assembly_number ( const char* text, int32_t& at, int64_t& value ) {

	int32_t i = at;
	bool negative = false;

	if ( text [ i ] == '-' || text [ i ] == '+' ) {

		negative = text [ i ] == '-';
		i++;

	}

	int32_t base = 10;

	if ( text [ i ] == '0' && ( text [ i + 1 ] == 'x' || text [ i + 1 ] == 'X' ) ) {

		base = 16;
		i += 2;

	} else if ( text [ i ] == '$' ) {

		base = 16;
		i++;

	}

	uint64_t number = 0;
	int32_t digits = 0;

	for ( ;; i++ ) {

		char c = fold_char ( text [ i ] );
		int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( base == 16 && c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1 );

		if ( digit < 0 )
			break;

		number = number * static_cast < uint64_t > ( base ) + static_cast < uint64_t > ( digit );
		digits++;

	}

	if ( !digits )
		return false;

	value = negative ? -static_cast < int64_t > ( number ) : static_cast < int64_t > ( number );
	at = i;

	return true;

}

int32_t isa::form_slot ( const compiled_entry& form, char letter ) {

	for ( int32_t k = 0; k < form.field_count; k++ ) {

		if ( form.letters [ k ] == letter )
			return k;

	}

	return -1;

}

bool isa::bind_field ( assembly_state& state, char letter, int64_t raw ) {

	int32_t slot = form_slot ( *state.form, letter );

	if ( slot < 0 )
		return false;

	int32_t width = state.form->widths [ slot ];
	uint64_t mask = width >= 64 ? ~0ull : ( 1ull << width ) - 1;
	int64_t clipped = static_cast < int64_t > ( static_cast < uint64_t > ( raw ) & mask );

	if ( state.bound [ slot ] && !state.soft [ slot ] )
		return state.values [ slot ] == clipped;

	state.bound [ slot ] = true;
	state.soft [ slot ] = false;
	state.values [ slot ] = clipped;

	return true;

}

bool isa::bind_placeholder ( assembly_state& state, const placeholder& item, int64_t value ) {

	int32_t slot = form_slot ( *state.form, item.letter );
	int64_t scale = item.scale ? item.scale : 1;
	bool target = item.style == 'k' || item.style == 'j' || item.style == 'g';

	if ( slot < 0 || target ) {

		if ( state.check_count >= assembly_checks )
			return false;

		bool first_target = target;

		for ( int32_t c = 0; c < state.check_count && first_target; c++ ) {

			char seen = state.checks [ c ].item.style;

			first_target = seen != 'k' && seen != 'j' && seen != 'g';

		}

		state.checks [ state.check_count ].item = item;
		state.checks [ state.check_count ].value = value;
		state.checks [ state.check_count ].primary = first_target;
		state.check_count++;

		if ( slot < 0 )
			return true;

	}

	int32_t width = state.form->widths [ slot ];
	uint64_t mask = width >= 64 ? ~0ull : ( 1ull << width ) - 1;
	int64_t raw = 0;

	switch ( item.style ) {

		case 's':
		case 'o':
		case 'q':
		case 'i':

			if ( value % scale )
				return false;

			raw = value / scale;

			if ( raw < 0 ? sign_extend ( static_cast < int64_t > ( static_cast < uint64_t > ( raw ) & mask ), width ) != raw : static_cast < uint64_t > ( raw ) > ( item.style == 'i' ? mask >> 1 : mask ) )
				return false;

			return bind_field ( state, item.letter, raw );

		case 'j': {

			int64_t delta = value - static_cast < int64_t > ( state.next );

			raw = delta % scale ? 0 : delta / scale;
			break;

		}

		case 'g':
			raw = static_cast < int64_t > ( static_cast < uint64_t > ( value ) & mask );
			break;

		case 'w':
		case 'h':
			return bind_field ( state, item.letter, value );

		default: {

			uint64_t number = static_cast < uint64_t > ( value );

			if ( ( number & item.merge ) != item.merge && !target )
				return false;

			number &= ~item.merge;

			if ( number % static_cast < uint64_t > ( scale ) && !target )
				return false;

			number /= static_cast < uint64_t > ( scale );

			if ( number > mask && !target )
				return false;

			raw = static_cast < int64_t > ( number );

			if ( !target )
				return bind_field ( state, item.letter, raw );

			break;

		}

	}

	if ( state.bound [ slot ] && !state.soft [ slot ] )
		return true;

	state.bound [ slot ] = true;
	state.soft [ slot ] = true;
	state.values [ slot ] = static_cast < int64_t > ( static_cast < uint64_t > ( raw ) & mask );

	return true;

}

void isa::probe_instruction ( const assembly_state& state, instruction& out ) {

	const compiled_entry& form = *state.form;

	out = instruction ( );
	out.address = state.address;
	out.cpu = state.cpu;
	out.row = state.row;
	out.count = form.units;
	out.length = static_cast < uint8_t > ( form.units * unit_bytes ( *state.cpu ) );

	for ( int32_t u = 0; u < form.units; u++ )
		out.units [ u ] = form.match [ u ];

	for ( int32_t k = 0; k < form.field_count; k++ ) {

		out.letters [ k ] = form.letters [ k ];
		out.widths [ k ] = form.widths [ k ];
		out.values [ k ] = state.bound [ k ] ? state.values [ k ] : 0;
		place_field ( *state.cpu, form, k, static_cast < uint64_t > ( out.values [ k ] ), out.units );

	}

	out.fields = form.field_count;

}

int32_t isa::render_probe ( const assembly_state& state, const placeholder& item, int64_t raw, char* out, int32_t room ) {

	assembly_state copy = state;
	int32_t slot = form_slot ( *state.form, item.letter );

	if ( slot < 0 )
		return 0;

	copy.bound [ slot ] = true;
	copy.values [ slot ] = raw;

	instruction ins;
	wchar_t wide [ 64 ];
	text_line line = { wide, 64, 0 };

	probe_instruction ( copy, ins );
	wide [ 0 ] = 0;
	put_placeholder ( line, ins, item );

	int32_t n = 0;

	for ( ; n < line.length && n < room - 1; n++ )
		out [ n ] = wide [ n ] < 128 ? static_cast < char > ( wide [ n ] ) : '?';

	out [ n ] = 0;

	return n;

}

bool isa::match_hooked ( assembly_state& state, const placeholder& item, const char* pattern, const char* text, int32_t ti ) {

	int32_t slot = form_slot ( *state.form, item.letter );

	if ( slot < 0 || state.form->widths [ slot ] > 12 )
		return false;

	int64_t limit = 1ll << state.form->widths [ slot ];
	int64_t from = state.bound [ slot ] && !state.soft [ slot ] ? state.values [ slot ] : 0;
	int64_t to = state.bound [ slot ] && !state.soft [ slot ] ? state.values [ slot ] + 1 : limit;

	for ( int64_t raw = from; raw < to; raw++ ) {

		char shown [ 64 ];
		int32_t length = render_probe ( state, item, raw, shown, 64 );

		if ( !length || shown [ 0 ] == '?' )
			continue;

		int32_t k = 0;

		while ( k < length && fold_char ( shown [ k ] ) == fold_char ( text [ ti + k ] ) )
			k++;

		if ( k < length || ( word_char ( shown [ length - 1 ] ) && word_char ( text [ ti + k ] ) && word_char ( pattern [ item.end ] ) == false && text [ ti + k ] != '.' ) )
			continue;

		assembly_state copy = state;

		if ( bind_field ( copy, item.letter, raw ) && match_template ( copy, pattern, item.end, text, ti + k ) ) {

			state = copy;

			return true;

		}

	}

	return false;

}

bool isa::match_template ( assembly_state& state, const char* pattern, int32_t pi, const char* text, int32_t ti ) {

	if ( ++state.depth > 20000 )
		return false;

	for ( ;; ) {

		char p = pattern [ pi ];

		if ( !p ) {

			ti = skip_spaces ( text, ti );

			return !text [ ti ];

		}

		if ( p == ' ' ) {

			if ( pi > 0 && word_char ( pattern [ pi - 1 ] ) && text [ ti ] != ' ' && text [ ti ] != '\t' && word_char ( text [ ti ] ) )
				return false;

			pi++;
			ti = skip_spaces ( text, ti );

			continue;

		}

		if ( p == '%' && pattern [ pi + 1 ] == '%' ) {

			if ( text [ ti ] != '%' )
				return false;

			pi += 2;
			ti++;

			continue;

		}

		if ( p == '%' ) {

			placeholder item;

			if ( !scan_placeholder ( pattern, pi, item ) )
				return false;

			if ( table_style ( item.style ) ) {

				int32_t table = item.style - 'A';

				if ( !state.cpu->tables || table >= state.cpu->table_count )
					return false;

				const name_table& names = state.cpu->tables [ table ];

				for ( int32_t index = 0; index < names.count; index++ ) {

					const char* name = names.names [ index ];

					if ( !name )
						continue;

					int32_t k = 0;

					while ( name [ k ] && fold_char ( name [ k ] ) == fold_char ( text [ ti + k ] ) )
						k++;

					if ( name [ k ] )
						continue;

					assembly_state copy = state;

					if ( bind_placeholder ( copy, item, index ) && match_template ( copy, pattern, item.end, text, ti + k ) ) {

						state = copy;

						return true;

					}

				}

				return false;

			}

			if ( item.style == 'h' ) {

				assembly_state copy = state;

				if ( match_hooked ( copy, item, pattern, text, ti ) ) {

					state = copy;

					return true;

				}

			}

			int32_t at = ti;
			int64_t value = 0;

			if ( !parse_assembly_number ( text, at, value ) ) {

				if ( item.style != 'q' )
					return false;

				value = 0;
				at = ti;

			}

			if ( !bind_placeholder ( state, item, value ) )
				return false;

			pi = item.end;
			ti = at;

			continue;

		}

		if ( fold_char ( p ) == fold_char ( text [ ti ] ) ) {

			pi++;
			ti++;

			continue;

		}

		int32_t at = skip_spaces ( text, ti );
		bool joined = word_char ( p ) && pi > 0 && word_char ( pattern [ pi - 1 ] );

		if ( at != ti && !joined && fold_char ( p ) == fold_char ( text [ at ] ) ) {

			pi++;
			ti = at + 1;

			continue;

		}

		return false;

	}

}

void isa::place_field ( const description& cpu, const compiled_entry& form, int32_t slot, uint64_t value, uint32_t* units ) {

	int32_t width = form.widths [ slot ];
	int32_t taken = 0;

	for ( int32_t step = 0; step < form.units; step++ ) {

		int32_t unit = cpu.high_first ? step : form.units - 1 - step;
		uint32_t bits = form.bits [ slot ] [ unit ];

		for ( int32_t b = cpu.unit_bits - 1; b >= 0; b-- ) {

			if ( !( ( bits >> b ) & 1 ) )
				continue;

			uint32_t bit = static_cast < uint32_t > ( ( value >> ( width - 1 - taken ) ) & 1 );

			units [ unit ] = ( units [ unit ] & ~( 1u << b ) ) | ( bit << b );
			taken++;

		}

	}

}

void isa::write_units ( const description& cpu, const uint32_t* units, int32_t count, uint8_t* out ) {

	int32_t size = unit_bytes ( cpu );

	for ( int32_t u = 0; u < count; u++ ) {

		for ( int32_t i = 0; i < size; i++ )
			out [ u * size + i ] = static_cast < uint8_t > ( units [ u ] >> ( cpu.big ? ( size - 1 - i ) * 8 : i * 8 ) );

	}

}

int64_t isa::wrap_delta ( const description& cpu, int64_t delta ) {

	if ( cpu.address_bits >= 64 || !cpu.address_bits )
		return delta;

	return sign_extend ( static_cast < int64_t > ( static_cast < uint64_t > ( delta ) & ( ( 1ull << cpu.address_bits ) - 1 ) ), cpu.address_bits );

}

void isa::set_unit_bit ( uint32_t* units, int32_t unit, int32_t bit, bool on ) {

	units [ unit ] = on ? units [ unit ] | ( 1u << bit ) : units [ unit ] & ~( 1u << bit );

}

bool isa::check_value ( const instruction& ins, const assembly_check& check, int64_t& value ) {

	char style = check.item.style;
	bool target = style == 'k' || style == 'j' || style == 'g';

	if ( !target || !ins.direct )
		return evaluate ( ins, check.item, value );

	if ( check.primary || !evaluate ( ins, check.item, value ) )
		value = static_cast < int64_t > ( ins.target );

	return true;

}

bool isa::verify_assembly ( const assembly_state& state, int32_t row, const uint32_t* units, assembled& out ) {

	const description& cpu = *state.cpu;
	instruction ins;
	uint8_t bytes [ entry_units * 4 ] = { };
	int32_t length = state.form->units * unit_bytes ( cpu );

	write_units ( cpu, units, state.form->units, bytes );

	if ( !try_entry ( cpu, row, units, state.form->units, bytes, static_cast < size_t > ( length ), state.address, ins ) )
		return false;

	for ( int32_t c = 0; c < state.check_count; c++ ) {

		int64_t value = 0;

		if ( !check_value ( ins, state.checks [ c ], value ) || value != state.checks [ c ].value )
			return false;

	}

	for ( int32_t i = 0; i < length; i++ )
		out.bytes [ i ] = bytes [ i ];

	out.length = length;
	out.row = row;

	return true;

}

bool isa::solve_targets ( assembly_state& state, int32_t row, uint32_t* units, assembled& out ) {

	if ( verify_assembly ( state, row, units, out ) )
		return true;

	if ( !state.check_count )
		return false;

	const description& cpu = *state.cpu;
	const compiled_entry& form = *state.form;
	int32_t free_unit [ 64 ];
	int32_t free_bit [ 64 ];
	int32_t free_count = 0;

	for ( int32_t u = 0; u < form.units && free_count < 64; u++ ) {

		for ( int32_t b = 0; b < cpu.unit_bits && free_count < 64; b++ ) {

			if ( ( ( form.mask [ u ] | cpu.fill ) >> b ) & 1 )
				continue;

			bool fixed = false;

			for ( int32_t k = 0; k < form.field_count && !fixed; k++ )
				fixed = state.bound [ k ] && !state.soft [ k ] && ( ( form.bits [ k ] [ u ] >> b ) & 1 );

			if ( fixed )
				continue;

			free_unit [ free_count ] = u;
			free_bit [ free_count ] = b;
			free_count++;

		}

	}

	if ( !free_count )
		return false;

	uint32_t base [ entry_units ] = { };

	for ( int32_t u = 0; u < form.units; u++ )
		base [ u ] = units [ u ];

	for ( int32_t f = 0; f < free_count; f++ )
		set_unit_bit ( base, free_unit [ f ], free_bit [ f ], false );

	uint8_t bytes [ entry_units * 4 ] = { };
	size_t length = static_cast < size_t > ( form.units * unit_bytes ( cpu ) );
	instruction ins;

	auto measure = [ & ] ( const uint32_t* probe, int64_t* values ) {

		write_units ( cpu, probe, form.units, bytes );

		if ( !try_entry ( cpu, row, probe, form.units, bytes, length, state.address, ins ) )
			return false;

		for ( int32_t c = 0; c < state.check_count; c++ ) {

			if ( !check_value ( ins, state.checks [ c ], values [ c ] ) )
				return false;

		}

		return true;

	};

	int64_t origin [ assembly_checks ] = { };

	if ( measure ( base, origin ) ) {

		int64_t effect [ 64 ] [ assembly_checks ] = { };
		bool usable [ 64 ] = { };

		for ( int32_t f = 0; f < free_count; f++ ) {

			uint32_t probe [ entry_units ] = { };
			int64_t values [ assembly_checks ] = { };

			for ( int32_t u = 0; u < form.units; u++ )
				probe [ u ] = base [ u ];

			set_unit_bit ( probe, free_unit [ f ], free_bit [ f ], true );

			if ( !measure ( probe, values ) )
				continue;

			int32_t touched = 0;

			for ( int32_t c = 0; c < state.check_count; c++ ) {

				effect [ f ] [ c ] = wrap_delta ( cpu, values [ c ] - origin [ c ] );
				touched += effect [ f ] [ c ] != 0;

			}

			usable [ f ] = touched == 1;

		}

		uint32_t solution [ entry_units ] = { };

		for ( int32_t u = 0; u < form.units; u++ )
			solution [ u ] = base [ u ];

		bool solved = true;

		for ( int32_t c = 0; c < state.check_count && solved; c++ ) {

			int64_t remain = wrap_delta ( cpu, state.checks [ c ].value - origin [ c ] );
			bool used [ 64 ] = { };

			for ( int32_t f = 0; f < free_count && remain < 0; f++ ) {

				if ( usable [ f ] && effect [ f ] [ c ] < 0 && effect [ f ] [ c ] <= remain ) {

					int64_t smallest = 0;
					int32_t pick = -1;

					for ( int32_t g = 0; g < free_count; g++ ) {

						if ( usable [ g ] && effect [ g ] [ c ] < 0 && ( pick < 0 || effect [ g ] [ c ] > smallest ) && effect [ g ] [ c ] <= remain ) {

							smallest = effect [ g ] [ c ];
							pick = g;

						}

					}

					f = pick;
					remain -= effect [ f ] [ c ];
					used [ f ] = true;
					set_unit_bit ( solution, free_unit [ f ], free_bit [ f ], true );

					break;

				}

			}

			for ( int32_t round = 0; round < free_count && remain > 0; round++ ) {

				int32_t pick = -1;

				for ( int32_t f = 0; f < free_count; f++ ) {

					if ( usable [ f ] && !used [ f ] && effect [ f ] [ c ] > 0 && effect [ f ] [ c ] <= remain && ( pick < 0 || effect [ f ] [ c ] > effect [ pick ] [ c ] ) )
						pick = f;

				}

				if ( pick < 0 )
					break;

				used [ pick ] = true;
				remain -= effect [ pick ] [ c ];
				set_unit_bit ( solution, free_unit [ pick ], free_bit [ pick ], true );

			}

			solved = remain == 0;

		}

		if ( solved && verify_assembly ( state, row, solution, out ) )
			return true;

	}

	if ( free_count > 10 )
		return false;

	for ( uint32_t combo = 0; combo < ( 1u << free_count ); combo++ ) {

		uint32_t probe [ entry_units ] = { };

		for ( int32_t u = 0; u < form.units; u++ )
			probe [ u ] = base [ u ];

		for ( int32_t f = 0; f < free_count; f++ )
			set_unit_bit ( probe, free_unit [ f ], free_bit [ f ], ( combo >> f ) & 1 );

		if ( verify_assembly ( state, row, probe, out ) )
			return true;

	}

	return false;

}

bool isa::assemble_entry ( const description& cpu, int32_t row, const char* text, uint64_t address, assembled& out ) {

	const entry& item = cpu.entries [ row ];
	const compiled_entry& form = cpu.cache->entries [ row ];

	if ( ( item.need & ~cpu.mode ) || ( item.deny & cpu.mode ) )
		return false;

	char combined [ name_room + syntax_room + 4 ];
	int32_t n = 0;

	for ( int32_t i = 0; item.name [ i ] && n < name_room + 2; i++ )
		combined [ n++ ] = item.name [ i ];

	if ( item.syntax && item.syntax [ 0 ] ) {

		if ( !cpu.algebraic )
			combined [ n++ ] = ' ';

		for ( int32_t i = 0; item.syntax [ i ] && n < name_room + syntax_room + 2; i++ )
			combined [ n++ ] = item.syntax [ i ];

	}

	combined [ n ] = 0;

	assembly_state state;

	state.cpu = &cpu;
	state.form = &form;
	state.row = row;
	state.address = address;
	state.next = address + static_cast < uint64_t > ( form.units * unit_bytes ( cpu ) );

	if ( !match_template ( state, combined, 0, text, skip_spaces ( text, 0 ) ) )
		return false;

	uint32_t units [ entry_units ] = { };

	for ( int32_t u = 0; u < form.units; u++ ) {

		uint32_t taken = form.mask [ u ];

		for ( int32_t k = 0; k < form.field_count; k++ )
			taken |= form.bits [ k ] [ u ];

		units [ u ] = form.match [ u ] | ( cpu.fill & ~taken );

	}

	for ( int32_t k = 0; k < form.field_count; k++ )
		place_field ( cpu, form, k, static_cast < uint64_t > ( state.values [ k ] ), units );

	return solve_targets ( state, row, units, out );

}

bool isa::assemble ( const description& cpu, const char* text, uint64_t address, assembled& out ) {

	out = assembled ( );

	if ( !text || !cpu.assembles || !prepare ( cpu ) || cpu.normalize )
		return false;

	if ( cpu.special ) {

		if ( cpu.special ( cpu, text, address, out ) && numbers_agree ( cpu, text, address, out ) )
			return true;

		out = assembled ( );

	}

	for ( int32_t row = 0; row < cpu.count; row++ ) {

		if ( assemble_entry ( cpu, row, text, address, out ) && numbers_agree ( cpu, text, address, out ) )
			return true;

	}

	return assemble_search ( cpu, text, address, out ) && numbers_agree ( cpu, text, address, out );

}

int32_t isa::text_numbers ( const char* text, int64_t* out, int32_t room ) {

	int32_t count = 0;

	for ( int32_t i = 0; text [ i ]; ) {

		char c = text [ i ];
		bool joined = i > 0 && ( word_char ( text [ i - 1 ] ) || text [ i - 1 ] == '.' );

		if ( c < '0' || c > '9' || joined ) {

			i++;

			continue;

		}

		bool negative = i > 0 && text [ i - 1 ] == '-' && ( i < 2 || !word_char ( text [ i - 2 ] ) );
		uint64_t number = 0;

		if ( c == '0' && ( text [ i + 1 ] == 'x' || text [ i + 1 ] == 'X' ) ) {

			i += 2;

			for ( ;; i++ ) {

				char h = text [ i ];
				int32_t digit = h >= '0' && h <= '9' ? h - '0' : ( h >= 'a' && h <= 'f' ? h - 'a' + 10 : ( h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1 ) );

				if ( digit < 0 )
					break;

				number = ( number << 4 ) | static_cast < uint64_t > ( digit );

			}

		} else {

			while ( text [ i ] >= '0' && text [ i ] <= '9' )
				number = number * 10 + static_cast < uint64_t > ( text [ i++ ] - '0' );

		}

		if ( word_char ( text [ i ] ) || !number )
			continue;

		if ( count < room )
			out [ count ] = negative ? -static_cast < int64_t > ( number ) : static_cast < int64_t > ( number );

		count++;

	}

	return count;

}

bool isa::numbers_agree ( const description& cpu, const char* text, uint64_t address, const assembled& made ) {

	instruction ins;

	if ( !decode ( cpu, made.bytes, static_cast < size_t > ( made.length ), address, ins ) )
		return false;

	wchar_t shown [ 200 ];
	char narrow [ 200 ];
	int32_t n = 0;

	format_text ( ins, shown, 200 );

	for ( int32_t i = 0; shown [ i ] && n < 199; i++ )
		narrow [ n++ ] = shown [ i ] < 128 ? static_cast < char > ( shown [ i ] ) : '?';

	narrow [ n ] = 0;

	int64_t typed [ 16 ];
	int64_t decoded [ 16 ];
	int32_t typed_count = text_numbers ( text, typed, 16 );
	int32_t decoded_count = text_numbers ( narrow, decoded, 16 );

	if ( typed_count != decoded_count || typed_count > 16 )
		return typed_count != decoded_count ? false : true;

	for ( int32_t i = 0; i < typed_count; i++ ) {

		if ( typed [ i ] != decoded [ i ] && ( static_cast < uint64_t > ( typed [ i ] ) & 0xFFFFFFFFull ) != ( static_cast < uint64_t > ( decoded [ i ] ) & 0xFFFFFFFFull ) )
			return false;

	}

	return true;

}