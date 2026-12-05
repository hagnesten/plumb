#include "cpus/m32r/hooks/hooks.h"

bool cpus::m32r::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 'd', value, width ) )
		return false;

	uint64_t origin = width == 8 ? out.address & ~3ull : out.address;
	uint64_t target = origin + static_cast < uint64_t > ( isa::sign_extend ( value, width ) * 4 );

	isa::set_field ( out, 't', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 64 );

	return true;

}

void cpus::m32r::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t first = ins.units [ 0 ];
	uint32_t op1 = first >> 12;
	int32_t r1 = static_cast < int32_t > ( ( first >> 8 ) & 15 );
	uint32_t op2 = ( first >> 4 ) & 15;
	int32_t r2 = static_cast < int32_t > ( first & 15 );
	uint64_t imm = ins.count > 1 ? ins.units [ 1 ] & 0xFFFF : 0;
	uint64_t simm = static_cast < uint64_t > ( isa::sign_extend ( static_cast < int64_t > ( imm ), 16 ) );
	uint64_t one = 0;

	if ( op1 == 0xE ) {

		isa::hold ( state, r1, ( ( static_cast < uint64_t > ( first & 0xFF ) << 16 ) | ins.units [ 1 ] ) & 0xFFFFFF );

		return;

	}

	if ( op1 == 0xD && op2 == 0xC ) {

		isa::hold ( state, r1, ( imm << 16 ) & 0xFFFFFFFF );

		return;

	}

	if ( op1 == 0x8 && ( op2 == 0xE || op2 == 0xA ) ) {

		if ( isa::holding ( state, r2, one ) )
			isa::hold ( state, r1, ( op2 == 0xE ? ( one | imm ) : ( one + simm ) ) & 0xFFFFFFFF );
		else
			isa::forget ( state, r1 );

		return;

	}

	if ( op1 == 0x1 && r1 == 0xF && op2 == 0xC ) {

		if ( state.form [ r2 ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ r2 ], 4, 0, isa::POINTER_TABLE );
		else if ( isa::holding ( state, r2, one ) )
			isa::land ( out, one );

		return;

	}

	if ( op1 == 0x1 && r1 == 0xE && op2 == 0xC ) {

		for ( int32_t r = 0; r < 8; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 14 );

		return;

	}

	if ( op1 == 0x0 && op2 == 0xA ) {

		uint64_t two = 0;

		if ( isa::holding ( state, r1, one ) && isa::holding ( state, r2, two ) )
			isa::hold ( state, r1, ( one + two ) & 0xFFFFFFFF );
		else if ( isa::holding ( state, r2, two ) )
			isa::base_of ( state, r1, two );
		else if ( isa::holding ( state, r1, one ) )
			isa::base_of ( state, r1, one );
		else
			isa::forget ( state, r1 );

		return;

	}

	if ( op1 == 0x2 && op2 == 0xC ) {

		if ( state.form [ r2 ] == isa::held::BASED )
			isa::entry_of ( state, r1, state.where [ r2 ], 4 );
		else if ( isa::holding ( state, r2, one ) ) {

			isa::load_from ( out, one, r1, 4, false );
			isa::forget ( state, r1 );

		} else
			isa::forget ( state, r1 );

		return;

	}

	if ( op1 == 0xA && ( op2 & 8 ) ) {

		if ( isa::holding ( state, r2, one ) )
			isa::refer ( out, ( one + simm ) & 0xFFFFFFFF, false );

		isa::forget ( state, r1 );

		return;

	}

	if ( op1 == 0xA || ( op1 == 0x2 && !( op2 & 8 ) ) ) {

		if ( op1 == 0xA && isa::holding ( state, r2, one ) )
			isa::refer ( out, ( one + simm ) & 0xFFFFFFFF, true );

		return;

	}

	if ( op1 == 0x7 || op1 == 0xB || op1 == 0xF || ( op1 == 0x0 && ( op2 == 4 || op2 == 5 ) ) || ( op1 == 0x8 && !r1 ) )
		return;

	isa::forget ( state, r1 );

}

bool cpus::m32r::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 2 && ( bytes [ 0 ] & 0xF0 ) == 0x20 && bytes [ 1 ] == 0x7F;

}