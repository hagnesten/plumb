#include "cpus/superh/hooks/hooks.h"

bool cpus::superh::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;
	uint64_t target = 0;

	if ( isa::field ( out, 'd', value, width ) )
		target = out.address + 4 + static_cast < uint64_t > ( isa::sign_extend ( value, width ) * 2 );
	else if ( isa::field ( out, 'p', value, width ) )
		target = ( out.address & ~3ull ) + 4 + static_cast < uint64_t > ( value ) * 4;
	else if ( isa::field ( out, 'q', value, width ) )
		target = out.address + 4 + static_cast < uint64_t > ( value ) * 2;
	else
		return false;

	isa::set_field ( out, 't', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 32 );

	return true;

}

void cpus::superh::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t w = ins.units [ 0 ];
	int32_t n = static_cast < int32_t > ( ( w >> 8 ) & 15 );
	int32_t m = static_cast < int32_t > ( ( w >> 4 ) & 15 );
	uint32_t top = w >> 12;
	uint32_t low = w & 15;
	uint64_t one = 0;
	uint64_t two = 0;
	int64_t target = 0;
	int32_t width = 0;

	isa::field ( ins, 't', target, width );

	switch ( top ) {

		case 0xE:
			isa::hold ( state, n, static_cast < uint64_t > ( isa::sign_extend ( w & 0xFF, 8 ) ) & 0xFFFFFFFFull );
			return;

		case 0xD:
			isa::forget ( state, n );
			isa::load_from ( out, static_cast < uint64_t > ( target ), n, 4, false );
			return;

		case 0x9:
			isa::forget ( state, n );
			isa::load_from ( out, static_cast < uint64_t > ( target ), n, 2, true );
			return;

		case 0x7:

			if ( isa::holding ( state, n, one ) )
				isa::hold ( state, n, ( one + static_cast < uint64_t > ( isa::sign_extend ( w & 0xFF, 8 ) ) ) & 0xFFFFFFFFull );
			else if ( state.form [ n ] != isa::held::BASED )
				isa::forget ( state, n );

			return;

		case 0xC:

			if ( ( ( w >> 8 ) & 15 ) == 7 ) {

				isa::hold ( state, 0, static_cast < uint64_t > ( target ) );
				out.valued = true;
				out.value = static_cast < uint64_t > ( target );

			} else if ( ( ( w >> 8 ) & 15 ) >= 4 && ( ( w >> 8 ) & 15 ) <= 6 )
				isa::forget ( state, 0 );
			else if ( ( ( w >> 8 ) & 15 ) >= 9 && ( ( w >> 8 ) & 15 ) <= 11 )
				isa::forget ( state, 0 );

			return;

		case 0x6:

			if ( low == 3 )
				isa::copy_reg ( state, n, m );
			else if ( low <= 2 && isa::holding ( state, m, one ) ) {

				isa::refer ( out, one, false );
				isa::forget ( state, n );

			} else if ( low == 2 && state.form [ m ] == isa::held::BASED )
				isa::entry_of ( state, n, state.where [ m ], 4 );
			else
				isa::forget ( state, n );

			if ( low >= 4 && low <= 6 && n != m && isa::holding ( state, m, one ) )
				isa::hold ( state, m, ( one + ( low == 4 ? 1 : ( low == 5 ? 2 : 4 ) ) ) & 0xFFFFFFFFull );

			return;

		case 0x3:

			if ( low == 12 ) {

				bool first = isa::holding ( state, n, one );
				bool second = isa::holding ( state, m, two );

				if ( first && second )
					isa::hold ( state, n, ( one + two ) & 0xFFFFFFFFull );
				else if ( first )
					isa::base_of ( state, n, one );
				else if ( second )
					isa::base_of ( state, n, two );
				else if ( state.form [ n ] != isa::held::BASED )
					isa::forget ( state, n );

				return;

			}

			if ( low != 0 && low != 2 && low != 3 && low != 6 && low != 7 && low != 5 && low != 13 )
				isa::forget ( state, n );

			return;

		case 0x0:

			if ( low == 3 && ( m == 0 || m == 2 ) ) {

				if ( isa::holding ( state, n, one ) )
					isa::land ( out, ( ins.address + 4 + one ) & 0xFFFFFFFFull );

				return;

			}

			if ( low == 0xE && isa::holding ( state, 0, one ) && isa::holding ( state, m, two ) )
				isa::refer ( out, ( one + two ) & 0xFFFFFFFFull, false );

			if ( low == 0xE && isa::holding ( state, 0, one ) != isa::holding ( state, m, two ) )
				isa::entry_of ( state, n, isa::holding ( state, 0, one ) ? one : two, 4 );
			else if ( low == 0xC || low == 0xD || low == 0xE || low == 2 || low == 9 || low == 0xA || low == 7 )
				isa::forget ( state, n );

			return;

		case 0x4:

			if ( low == 0xB && ( m == 0 || m == 2 ) ) {

				if ( isa::holding ( state, n, one ) )
					isa::land ( out, one );
				else if ( state.form [ n ] == isa::held::ENTRY && m == 2 )
					isa::table_at ( out, state.where [ n ], 4, 0, isa::POINTER_TABLE );

				return;

			}

			if ( low <= 1 || low == 4 || low == 5 || low == 8 || low == 9 || low == 12 || low == 13 )
				isa::forget ( state, n );

			if ( low == 2 || low == 3 )
				isa::forget ( state, n );

			return;

		case 0x5:

			if ( isa::holding ( state, m, one ) )
				isa::refer ( out, ( one + ( w & 15 ) * 4 ) & 0xFFFFFFFFull, false );

			isa::forget ( state, n );

			return;

		case 0x8:

			if ( ( ( w >> 8 ) & 15 ) == 4 || ( ( w >> 8 ) & 15 ) == 5 )
				isa::forget ( state, 0 );

			return;

		default:
			return;

	}

}

bool cpus::superh::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 2 )
		return false;

	uint32_t w = cpu.big ? ( static_cast < uint32_t > ( bytes [ 0 ] ) << 8 ) | bytes [ 1 ] : ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | bytes [ 0 ];

	return w == 0x4F22 || w == 0x2FE6 || w == 0x2FD6 || w == 0x2FC6 || w == 0x2F86;

}
