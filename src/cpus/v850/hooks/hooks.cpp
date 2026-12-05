#include "cpus/v850/hooks/hooks.h"

bool cpus::v850::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 'd', value, width ) )
		return false;

	uint64_t target = out.address + static_cast < uint64_t > ( isa::sign_extend ( value, width ) * 2 );

	isa::set_field ( out, 't', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 64 );

	return true;

}

void cpus::v850::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t first = ins.units [ 0 ];
	uint32_t op = ( first >> 5 ) & 0x3F;
	int32_t reg2 = static_cast < int32_t > ( first >> 11 );
	int32_t reg1 = static_cast < int32_t > ( first & 31 );
	uint64_t imm = ins.count > 1 ? ins.units [ 1 ] & 0xFFFF : 0;
	uint64_t simm = static_cast < uint64_t > ( isa::sign_extend ( static_cast < int64_t > ( imm ), 16 ) );
	uint64_t one = 0;
	uint64_t two = 0;

	isa::hold ( state, 0, 0 );

	if ( op == 0x03 && !reg2 ) {

		if ( state.form [ reg1 ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ reg1 ], state.size [ reg1 ], 0, isa::POINTER_TABLE );
		else if ( isa::holding ( state, reg1, one ) )
			isa::land ( out, one & 0xFFFFFFFF );

		return;

	}

	if ( ( op >> 1 ) == 0x1E ) {

		if ( reg2 ) {

			for ( int32_t r = 1; r < 20; r++ )
				isa::forget ( state, r );

			isa::forget ( state, 31 );

		}

		return;

	}

	bool known = isa::holding ( state, reg1, one );

	switch ( op ) {

		case 0x32:

			if ( known && reg2 )
				isa::hold ( state, reg2, ( one + ( imm << 16 ) ) & 0xFFFFFFFF );
			else
				isa::forget ( state, reg2 );

			return;

		case 0x30:
		case 0x31:

			if ( known && reg2 )
				isa::hold ( state, reg2, ( one + simm ) & 0xFFFFFFFF );
			else
				isa::forget ( state, reg2 );

			return;

		case 0x34:

			if ( known && reg2 )
				isa::hold ( state, reg2, ( one | imm ) & 0xFFFFFFFF );
			else
				isa::forget ( state, reg2 );

			return;

		case 0x0E:

			if ( !reg2 )
				return;

			if ( known && isa::holding ( state, reg2, two ) )
				isa::hold ( state, reg2, ( one + two ) & 0xFFFFFFFF );
			else if ( known )
				isa::base_of ( state, reg2, one );
			else if ( isa::holding ( state, reg2, two ) )
				isa::base_of ( state, reg2, two );
			else
				isa::forget ( state, reg2 );

			return;

		case 0x38:
		case 0x39:

			if ( state.form [ reg1 ] == isa::held::BASED && !( imm & ~1ull ) && op == 0x39 && ( imm & 1 ) )
				isa::entry_of ( state, reg2, state.where [ reg1 ], 4 );
			else {

				if ( known )
					isa::load_from ( out, ( one + ( simm & ~1ull ) ) & 0xFFFFFFFF, reg2, op == 0x38 ? 1 : ( ( imm & 1 ) ? 4 : 2 ), op == 0x38 || !( imm & 1 ) );

				isa::forget ( state, reg2 );

			}

			return;

		case 0x3A:
		case 0x3B:

			if ( known )
				isa::refer ( out, ( one + ( simm & ~1ull ) ) & 0xFFFFFFFF, true );

			return;

		default:

			if ( ( op & 0x38 ) == 0x18 || ( op & 0x3C ) == 0x2C || op == 0x3E || op == 0x0B || op == 0x0F || op == 0x13 )
				return;

			if ( reg2 )
				isa::forget ( state, reg2 );

			return;

	}

}

bool cpus::v850::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 2 )
		return false;

	uint32_t half = bytes [ 0 ] | ( bytes [ 1 ] << 8 );

	return ( half & 0xFFF0 ) == 0x1A50;

}