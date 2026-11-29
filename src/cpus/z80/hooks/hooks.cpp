#include "cpus/z80/hooks/hooks.h"

int32_t cpus::z80::pair_slot ( const char* text ) {

	if ( isa::same_name ( text, "bc" ) )
		return SLOT_BC;

	if ( isa::same_name ( text, "de" ) )
		return SLOT_DE;

	if ( isa::same_name ( text, "hl" ) )
		return SLOT_HL;

	if ( isa::same_name ( text, "ix" ) )
		return SLOT_IX;

	if ( isa::same_name ( text, "iy" ) )
		return SLOT_IY;

	return -1;

}

int32_t cpus::z80::half_slot ( const char* text ) {

	if ( isa::same_name ( text, "a" ) )
		return SLOT_A;

	if ( isa::same_name ( text, "b" ) || isa::same_name ( text, "c" ) )
		return SLOT_BC;

	if ( isa::same_name ( text, "d" ) || isa::same_name ( text, "e" ) )
		return SLOT_DE;

	if ( isa::same_name ( text, "h" ) || isa::same_name ( text, "l" ) )
		return SLOT_HL;

	if ( isa::same_name ( text, "ixh" ) || isa::same_name ( text, "ixl" ) )
		return SLOT_IX;

	if ( isa::same_name ( text, "iyh" ) || isa::same_name ( text, "iyl" ) )
		return SLOT_IY;

	return -1;

}

bool cpus::z80::inside ( const char* text, char* out, int32_t room ) {

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	if ( length < 3 || ( text [ 0 ] != '(' && text [ 0 ] != '[' ) || ( text [ length - 1 ] != ')' && text [ length - 1 ] != ']' ) )
		return false;

	int32_t at = 0;

	for ( int32_t i = 1; i < length - 1 && at < room - 1; i++ )
		out [ at++ ] = text [ i ];

	out [ at ] = 0;

	return true;

}

void cpus::z80::through ( isa::tracked& state, int32_t pair, uint64_t step, isa::insight& out, int32_t to ) {

	uint64_t value = 0;

	if ( isa::holding ( state, pair, value ) ) {

		isa::refer ( out, value & 0xFFFF, false );

		if ( to != pair )
			isa::forget ( state, to );

		if ( step == 1 || step == 0xFFFF )
			isa::hold ( state, pair, ( value + step ) & 0xFFFF );
		else if ( to == pair )
			isa::forget ( state, pair );

		return;

	}

	if ( state.form [ pair ] == isa::held::BASED ) {

		uint64_t base = state.where [ pair ];

		if ( to == SLOT_A )
			isa::entry_of ( state, to, base, 1 );
		else
			isa::entry_of ( state, to, base, 2 );

		if ( to == pair )
			return;

		return;

	}

	isa::forget ( state, to );

}

void cpus::z80::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	char first [ 40 ] = { };
	char second [ 40 ] = { };
	char inner [ 40 ] = { };
	int32_t count = isa::operand_count ( ins );
	uint64_t value = 0;
	uint64_t other = 0;

	if ( count > 0 )
		isa::operand_narrow ( ins, 0, first, 40 );

	if ( count > 1 )
		isa::operand_narrow ( ins, 1, second, 40 );

	if ( isa::named ( ins, "ld" ) || isa::named ( ins, "ldh" ) ) {

		if ( inside ( first, inner, 40 ) )
			return;

		int32_t pair = pair_slot ( first );

		if ( pair >= 0 ) {

			if ( !inside ( second, inner, 40 ) && pair_slot ( second ) < 0 && isa::operand_value ( ins, 1, value ) )
				isa::hold ( state, pair, value & 0xFFFF );
			else if ( pair_slot ( second ) >= 0 )
				isa::copy_reg ( state, pair, pair_slot ( second ) );
			else
				isa::forget ( state, pair );

			return;

		}

		int32_t half = half_slot ( first );

		if ( half < 0 )
			return;

		if ( inside ( second, inner, 40 ) ) {

			uint64_t step = 0;
			int32_t length = 0;

			while ( inner [ length ] )
				length++;

			if ( length == 3 && inner [ 2 ] == '+' ) {

				step = 1;
				inner [ 2 ] = 0;

			} else if ( length == 3 && inner [ 2 ] == '-' ) {

				step = 0xFFFF;
				inner [ 2 ] = 0;

			}

			int32_t base = pair_slot ( inner );

			if ( base >= 0 && base != SLOT_IX && base != SLOT_IY )
				through ( state, base, step, out, half );
			else
				isa::forget ( state, half );

			return;

		}

		int32_t source = half_slot ( second );

		if ( source >= 0 ) {

			if ( source == SLOT_A && half != SLOT_A && state.form [ SLOT_A ] == isa::held::ENTRY )
				isa::entry_of ( state, half, state.where [ SLOT_A ], 2 );
			else if ( half != SLOT_A && isa::holding ( state, half, value ) )
				isa::base_of ( state, half, value );
			else if ( half != SLOT_A && state.form [ half ] == isa::held::BASED )
				return;
			else if ( half == SLOT_A && source == SLOT_A )
				return;
			else
				isa::forget ( state, half );

			return;

		}

		if ( half == SLOT_A && isa::operand_value ( ins, 1, value ) && !inside ( second, inner, 40 ) )
			isa::hold ( state, SLOT_A, value & 0xFF );
		else
			isa::forget ( state, half );

		return;

	}

	int32_t pair = pair_slot ( first );

	if ( ( isa::named ( ins, "add" ) || isa::named ( ins, "adc" ) || isa::named ( ins, "sbc" ) ) && pair >= 0 && count == 2 ) {

		int32_t source = pair_slot ( second );
		bool known = isa::holding ( state, pair, value );
		bool given = source >= 0 && isa::holding ( state, source, other );

		if ( known && given && isa::named ( ins, "add" ) )
			isa::hold ( state, pair, ( value + other ) & 0xFFFF );
		else if ( known )
			isa::base_of ( state, pair, value );
		else if ( given && state.form [ pair ] != isa::held::BASED )
			isa::base_of ( state, pair, other );
		else if ( state.form [ pair ] != isa::held::BASED )
			isa::forget ( state, pair );

		return;

	}

	if ( ( isa::named ( ins, "inc" ) || isa::named ( ins, "dec" ) ) && count == 1 ) {

		if ( pair >= 0 ) {

			if ( isa::holding ( state, pair, value ) )
				isa::hold ( state, pair, ( isa::named ( ins, "inc" ) ? value + 1 : value - 1 ) & 0xFFFF );

			return;

		}

		int32_t half = half_slot ( first );

		if ( half >= 0 && !( half != SLOT_A && state.form [ half ] == isa::held::BASED ) )
			isa::forget ( state, half );

		return;

	}

	if ( isa::named ( ins, "ex" ) ) {

		if ( isa::same_name ( first, "de" ) && isa::same_name ( second, "hl" ) )
			isa::swap_regs ( state, SLOT_DE, SLOT_HL );
		else if ( pair_slot ( second ) >= 0 )
			isa::forget ( state, pair_slot ( second ) );
		else
			isa::forget ( state, SLOT_A );

		return;

	}

	if ( isa::named ( ins, "pop" ) ) {

		isa::forget ( state, pair >= 0 ? pair : SLOT_A );

		return;

	}

	if ( isa::named ( ins, "jp" ) && count == 1 ) {

		int32_t through_pair = inside ( first, inner, 40 ) ? pair_slot ( inner ) : pair;

		if ( through_pair < 0 )
			return;

		if ( isa::holding ( state, through_pair, value ) )
			isa::land ( out, value & 0xFFFF );
		else if ( state.form [ through_pair ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ through_pair ], 2, 0, isa::POINTER_TABLE );
		else if ( state.form [ through_pair ] == isa::held::BASED )
			isa::table_at ( out, state.where [ through_pair ], 3, 0, isa::STUB_TABLE );

		return;

	}

	const char* blocks [ ] = { "ldir", "lddr", "ldi", "ldd", "cpir", "cpdr", "cpi", "cpd", "inir", "indr", "ini", "ind", "otir", "otdr", "outi", "outd", "exx" };

	for ( const char* name : blocks ) {

		if ( isa::named ( ins, name ) ) {

			isa::forget ( state, SLOT_BC );
			isa::forget ( state, SLOT_DE );
			isa::forget ( state, SLOT_HL );

			return;

		}

	}

	if ( isa::named ( ins, "djnz" ) ) {

		isa::forget ( state, SLOT_BC );

		return;

	}

	const char* implicit [ ] = { "sub", "and", "or", "xor", "neg", "cpl", "daa", "rla", "rra", "rlca", "rrca", "rrd", "rld" };

	for ( const char* name : implicit ) {

		if ( isa::named ( ins, name ) ) {

			isa::forget ( state, SLOT_A );

			return;

		}

	}

	if ( isa::named ( ins, "cp" ) || isa::named ( ins, "bit" ) || isa::named ( ins, "push" ) || ins.control != isa::flow::NONE || count == 0 )
		return;

	if ( pair >= 0 ) {

		isa::forget ( state, pair );

		return;

	}

	int32_t half = half_slot ( first );

	if ( half < 0 && count > 1 )
		half = half_slot ( second );

	if ( half >= 0 )
		isa::forget ( state, half );

}

bool cpus::z80::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size >= 8 && bytes [ 0 ] == 0xDD && bytes [ 1 ] == 0xE5 && bytes [ 2 ] == 0xDD && bytes [ 3 ] == 0x21 && bytes [ 4 ] == 0x00 && bytes [ 5 ] == 0x00 && bytes [ 6 ] == 0xDD && bytes [ 7 ] == 0x39 )
		return true;

	return size >= 4 && bytes [ 0 ] == 0xF5 && bytes [ 1 ] == 0xC5 && bytes [ 2 ] == 0xD5 && bytes [ 3 ] == 0xE5;

}
