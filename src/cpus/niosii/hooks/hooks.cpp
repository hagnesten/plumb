#include "cpus/niosii/hooks/hooks.h"

bool cpus::niosii::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 'd', value, width ) )
		return false;

	uint64_t target = ( out.address & 0xF0000000ull ) | ( static_cast < uint64_t > ( value ) << 2 );

	isa::set_field ( out, 't', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 64 );

	return true;

}

void cpus::niosii::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t w = ins.units [ 0 ];
	uint32_t op = w & 0x3F;
	int32_t a = static_cast < int32_t > ( w >> 27 );
	int32_t b = static_cast < int32_t > ( ( w >> 22 ) & 31 );
	int32_t c = static_cast < int32_t > ( ( w >> 17 ) & 31 );
	uint32_t opx = ( w >> 11 ) & 0x3F;
	uint64_t imm = ( w >> 6 ) & 0xFFFF;
	uint64_t simm = static_cast < uint64_t > ( isa::sign_extend ( static_cast < int64_t > ( imm ), 16 ) );
	uint64_t one = 0;
	uint64_t two = 0;

	isa::hold ( state, 0, 0 );

	if ( op == 0x3A ) {

		bool first = isa::holding ( state, a, one );
		bool second = isa::holding ( state, b, two );

		if ( opx == 0x0D ) {

			if ( state.form [ a ] == isa::held::ENTRY )
				isa::table_at ( out, state.where [ a ], state.size [ a ], 0, isa::POINTER_TABLE );
			else if ( first )
				isa::land ( out, one & 0xFFFFFFFF );

			return;

		}

		if ( opx == 0x1D ) {

			if ( first )
				isa::land ( out, one & 0xFFFFFFFF );

			for ( int32_t r = 1; r < 16; r++ )
				isa::forget ( state, r );

			isa::forget ( state, 31 );

			return;

		}

		if ( opx == 0x31 && c ) {

			if ( first && second )
				isa::hold ( state, c, ( one + two ) & 0xFFFFFFFF );
			else if ( first && state.form [ b ] != isa::held::BASED )
				isa::base_of ( state, c, one );
			else if ( second && state.form [ a ] != isa::held::BASED )
				isa::base_of ( state, c, two );
			else
				isa::forget ( state, c );

			return;

		}

		if ( c && opx != 0x2E && opx != 0x05 && opx != 0x01 && opx != 0x09 && opx != 0x36 && opx != 0x04 && opx != 0x0C && opx != 0x29 )
			isa::forget ( state, c );

		return;

	}

	if ( op == 0x00 ) {

		for ( int32_t r = 1; r < 16; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 31 );

		return;

	}

	bool known = isa::holding ( state, a, one );

	switch ( op ) {

		case 0x34:

			if ( !a && b )
				isa::hold ( state, b, ( imm << 16 ) & 0xFFFFFFFF );
			else if ( known && b )
				isa::hold ( state, b, ( one | ( imm << 16 ) ) & 0xFFFFFFFF );
			else
				isa::forget ( state, b );

			return;

		case 0x04:

			if ( known && b )
				isa::hold ( state, b, ( one + simm ) & 0xFFFFFFFF );
			else
				isa::forget ( state, b );

			return;

		case 0x14:

			if ( known && b )
				isa::hold ( state, b, ( one | imm ) & 0xFFFFFFFF );
			else
				isa::forget ( state, b );

			return;

		case 0x17:
		case 0x37:

			if ( state.form [ a ] == isa::held::BASED && !imm )
				isa::entry_of ( state, b, state.where [ a ], 4 );
			else if ( known ) {

				isa::load_from ( out, ( one + simm ) & 0xFFFFFFFF, b, 4, false );
				isa::forget ( state, b );

			} else
				isa::forget ( state, b );

			return;

		case 0x05:
		case 0x0D:
		case 0x15:
		case 0x25:
		case 0x2D:
		case 0x35:

			if ( known )
				isa::refer ( out, ( one + simm ) & 0xFFFFFFFF, true );

			return;

		case 0x03:
		case 0x07:
		case 0x0B:
		case 0x0F:
		case 0x23:
		case 0x27:
		case 0x2B:
		case 0x2F:

			if ( known )
				isa::refer ( out, ( one + simm ) & 0xFFFFFFFF, false );

			isa::forget ( state, b );

			return;

		case 0x06:
		case 0x0E:
		case 0x16:
		case 0x1E:
		case 0x26:
		case 0x2E:
		case 0x36:
		case 0x01:
		case 0x13:
		case 0x1B:
		case 0x33:
		case 0x3B:
			return;

		default:
			isa::forget ( state, b );
			return;

	}

}

bool cpus::niosii::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	uint32_t word = bytes [ 0 ] | ( bytes [ 1 ] << 8 ) | ( bytes [ 2 ] << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	return ( word & 0xFFC0003F ) == 0xDEC00004 && ( word & 0x00200000 );

}