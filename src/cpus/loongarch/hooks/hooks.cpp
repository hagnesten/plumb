#include "cpus/loongarch/hooks/hooks.h"

bool cpus::loongarch::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t low = 0;
	int64_t high = 0;
	int32_t low_width = 0;
	int32_t high_width = 0;

	if ( !isa::field ( out, 'l', low, low_width ) )
		return false;

	int64_t offset = low;
	int32_t width = low_width;

	if ( isa::field ( out, 'h', high, high_width ) ) {

		offset = low | ( high << low_width );
		width = low_width + high_width;

	}

	isa::set_field ( out, 't', static_cast < int64_t > ( out.address + static_cast < uint64_t > ( isa::sign_extend ( offset, width ) * 4 ) ), 64 );

	return true;

}

void cpus::loongarch::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t w = ins.units [ 0 ];
	int32_t rd = static_cast < int32_t > ( w & 31 );
	int32_t rj = static_cast < int32_t > ( ( w >> 5 ) & 31 );
	int32_t rk = static_cast < int32_t > ( ( w >> 10 ) & 31 );
	int64_t si12 = isa::sign_extend ( ( w >> 10 ) & 0xFFF, 12 );
	int64_t si14 = isa::sign_extend ( ( w >> 10 ) & 0x3FFF, 14 );
	int64_t si16 = isa::sign_extend ( ( w >> 10 ) & 0xFFFF, 16 );
	int64_t si20 = isa::sign_extend ( ( w >> 5 ) & 0xFFFFF, 20 );
	uint32_t top6 = w >> 26;
	uint32_t top7 = w >> 25;
	uint32_t top8 = w >> 24;
	uint32_t top10 = w >> 22;
	uint32_t top15 = w >> 17;
	uint32_t top17 = w >> 15;
	uint64_t pc = ins.address;
	uint64_t one = 0;
	uint64_t two = 0;
	bool first = false;
	bool second = false;

	isa::hold ( state, 0, 0 );
	first = isa::holding ( state, rj, one );
	second = isa::holding ( state, rk, two );

	if ( top7 >= 0x0A && top7 <= 0x0F ) {

		uint64_t value = 0;
		uint64_t mine = 0;

		switch ( top7 ) {

			case 0x0A:
				value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( si20 << 12 ) ) ) );
				break;

			case 0x0B:

				if ( !isa::holding ( state, rd, mine ) ) {

					isa::forget ( state, rd );

					return;

				}

				value = ( mine & 0xFFFFFFFFull ) | ( static_cast < uint64_t > ( si20 ) << 32 );

				break;

			case 0x0C:
				value = pc + static_cast < uint64_t > ( si20 * 4 );
				break;

			case 0x0D:
				value = ( pc & ~0xFFFull ) + static_cast < uint64_t > ( si20 * 4096 );
				break;

			case 0x0E:
				value = pc + static_cast < uint64_t > ( si20 * 4096 );
				break;

			default:
				value = pc + static_cast < uint64_t > ( si20 * 262144 );
				break;

		}

		if ( rd )
			isa::hold ( state, rd, value );

		if ( top7 == 0x0C ) {

			out.valued = true;
			out.value = value;

		}

		return;

	}

	if ( top10 == 0x0C || top10 == 0x0A || top10 == 0x0B || top10 == 0x0E || top6 == 0x04 ) {

		if ( !rd )
			return;

		if ( !first ) {

			isa::forget ( state, rd );

			return;

		}

		uint64_t value = 0;

		if ( top10 == 0x0C )
			value = ( one & 0x000FFFFFFFFFFFFFull ) | ( static_cast < uint64_t > ( si12 ) << 52 );
		else if ( top10 == 0x0A )
			value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( static_cast < uint32_t > ( one + static_cast < uint64_t > ( si12 ) ) ) ) );
		else if ( top10 == 0x0B )
			value = one + static_cast < uint64_t > ( si12 );
		else if ( top10 == 0x0E )
			value = one | ( ( w >> 10 ) & 0xFFF );
		else
			value = one + static_cast < uint64_t > ( si16 * 65536 );

		isa::hold ( state, rd, value );
		out.valued = true;
		out.value = value;

		return;

	}

	if ( top17 == 0x21 || top17 == 0x20 || ( top17 == 0x2A && !rk ) ) {

		if ( !rd )
			return;

		if ( top17 == 0x2A )
			isa::copy_reg ( state, rd, rj );
		else if ( first && second )
			isa::hold ( state, rd, one + two );
		else if ( first )
			isa::base_of ( state, rd, one );
		else if ( second )
			isa::base_of ( state, rd, two );
		else
			isa::forget ( state, rd );

		return;

	}

	if ( top15 == 0x16 ) {

		if ( second && !first && rd )
			isa::base_of ( state, rd, two );
		else if ( rd )
			isa::forget ( state, rd );

		return;

	}

	if ( ( top10 >= 0xA0 && top10 <= 0xAA && top10 != 0xA4 && top10 != 0xA5 && top10 != 0xA6 && top10 != 0xA7 ) || top8 == 0x24 || top8 == 0x26 ) {

		int64_t offset = top8 == 0x24 || top8 == 0x26 ? si14 * 4 : si12;
		uint8_t size = top10 == 0xA3 || top8 == 0x26 ? 8 : 4;

		if ( first )
			isa::refer ( out, one + static_cast < uint64_t > ( offset ), false );

		if ( !rd )
			return;

		if ( !first && !offset && state.form [ rj ] == isa::held::BASED )
			isa::entry_of ( state, rd, state.where [ rj ], size );
		else
			isa::forget ( state, rd );

		return;

	}

	if ( ( top10 >= 0xA4 && top10 <= 0xA7 ) || top8 == 0x25 || top8 == 0x27 || top10 == 0xAD || top10 == 0xAF ) {

		int64_t offset = top8 == 0x25 || top8 == 0x27 ? si14 * 4 : si12;

		if ( first )
			isa::refer ( out, one + static_cast < uint64_t > ( offset ), true );

		return;

	}

	if ( top10 == 0xAC || top10 == 0xAE ) {

		if ( first )
			isa::refer ( out, one + static_cast < uint64_t > ( si12 ), false );

		return;

	}

	if ( top17 == 0x7000 || top17 == 0x7008 || top17 == 0x7010 || top17 == 0x7018 || top17 == 0x7040 || top17 == 0x7048 || top17 == 0x7050 ) {

		if ( !rd )
			return;

		if ( first != second )
			isa::entry_of ( state, rd, first ? one : two, static_cast < uint8_t > ( top17 == 0x7018 ? 8 : 4 ) );
		else
			isa::forget ( state, rd );

		return;

	}

	if ( top6 == 0x13 ) {

		if ( first )
			isa::land ( out, one + static_cast < uint64_t > ( si16 * 4 ) );
		else if ( !si16 && state.form [ rj ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ rj ], state.size [ rj ], 0, isa::POINTER_TABLE );

		if ( rd )
			isa::forget ( state, rd );

		return;

	}

	if ( ins.control != isa::flow::NONE || ins.writes || !rd )
		return;

	isa::forget ( state, rd );

}

bool cpus::loongarch::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	uint32_t w = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	return ( w & 0xFFE003FFu ) == 0x02E00063u;

}
