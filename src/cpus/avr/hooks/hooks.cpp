#include "cpus/avr/hooks/hooks.h"

bool cpus::avr::two_words ( uint32_t word ) {

	return ( word & 0xFE0Eu ) == 0x940Cu || ( word & 0xFE0Eu ) == 0x940Eu || ( word & 0xFE0Fu ) == 0x9000u || ( word & 0xFE0Fu ) == 0x9200u;

}

bool cpus::avr::pointer_value ( const isa::tracked& state, int32_t low, uint64_t& value ) {

	uint64_t one = 0;
	uint64_t two = 0;

	if ( !isa::holding ( state, low, one ) || !isa::holding ( state, low + 1, two ) )
		return false;

	value = ( one & 0xFF ) | ( ( two & 0xFF ) << 8 );

	return true;

}

void cpus::avr::step_pointer ( isa::tracked& state, int32_t low, int64_t step ) {

	uint64_t value = 0;

	if ( !pointer_value ( state, low, value ) )
		return;

	value = ( value + static_cast < uint64_t > ( step ) ) & 0xFFFF;
	isa::hold ( state, low, value & 0xFF );
	isa::hold ( state, low + 1, value >> 8 );

}

void cpus::avr::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t w = ins.units [ 0 ];
	int32_t d5 = static_cast < int32_t > ( ( w >> 4 ) & 31 );
	int32_t r5 = static_cast < int32_t > ( ( w & 15 ) | ( ( w >> 5 ) & 16 ) );
	int32_t d16 = 16 + static_cast < int32_t > ( ( w >> 4 ) & 15 );
	uint64_t k8 = ( ( w >> 4 ) & 0xF0 ) | ( w & 15 );
	uint64_t value = 0;
	uint64_t z = 0;
	bool zknown = pointer_value ( state, 30, z );
	bool zbased = state.form [ 30 ] == isa::held::BASED && state.form [ 31 ] == isa::held::BASED;

	if ( ( w & 0xF000 ) == 0xE000 ) {

		isa::hold ( state, d16, k8 );

		return;

	}

	if ( ( w & 0xFF00 ) == 0x0100 ) {

		int32_t to = static_cast < int32_t > ( ( w >> 4 ) & 15 ) * 2;
		int32_t from = static_cast < int32_t > ( w & 15 ) * 2;

		isa::copy_reg ( state, to, from );
		isa::copy_reg ( state, to + 1, from + 1 );

		return;

	}

	if ( ( w & 0xFC00 ) == 0x2C00 ) {

		isa::copy_reg ( state, d5, r5 );

		return;

	}

	if ( ( w & 0xF000 ) == 0x5000 ) {

		if ( isa::holding ( state, d16, value ) )
			isa::hold ( state, d16, ( value - k8 ) & 0xFF );
		else if ( d16 == 30 ) {

			isa::forget ( state, 30 );
			state.form [ 30 ] = isa::held::NONE;
			state.size [ 30 ] = 0;
			state.where [ 30 ] = k8;
			state.value [ 30 ] = 0x100;

		} else
			isa::forget ( state, d16 );

		return;

	}

	if ( ( w & 0xF000 ) == 0x4000 ) {

		if ( d16 == 31 && !isa::holding ( state, 30, value ) && state.value [ 30 ] == 0x100 && !isa::holding ( state, 31, value ) ) {

			uint64_t added = ( 0x10000 - ( ( k8 << 8 ) | state.where [ 30 ] ) ) & 0xFFFF;

			isa::base_of ( state, 30, added );
			isa::base_of ( state, 31, added );

		} else if ( isa::holding ( state, d16, value ) )
			isa::hold ( state, d16, ( value - k8 ) & 0xFF );
		else
			isa::forget ( state, d16 );

		return;

	}

	if ( ( w & 0xFC00 ) == 0x0C00 && d5 == 30 ) {

		if ( zknown && !isa::holding ( state, r5, value ) ) {

			isa::base_of ( state, 30, z );
			isa::base_of ( state, 31, z );

		} else if ( !zbased )
			isa::forget ( state, 30 );

		return;

	}

	if ( ( w & 0xFC00 ) == 0x1C00 && d5 == 31 && zbased )
		return;

	if ( ( w & 0xFE0C ) == 0x9004 || w == 0x95C8 || w == 0x95D8 ) {

		if ( zknown )
			isa::refer ( out, z, false );
		else if ( zbased )
			isa::refer ( out, state.where [ 30 ], false );

		if ( ( w & 0xFE0C ) == 0x9004 ) {

			if ( w & 1 )
				step_pointer ( state, 30, 1 );

			if ( d5 != 30 && d5 != 31 )
				isa::forget ( state, d5 );
			else {

				isa::forget ( state, 30 );
				isa::forget ( state, 31 );

			}

		} else
			isa::forget ( state, 0 );

		return;

	}

	if ( w == 0x9409 || w == 0x9509 || w == 0x9419 || w == 0x9519 ) {

		if ( zknown )
			isa::land ( out, z * 2 );
		else if ( zbased && ( w == 0x9409 || w == 0x9419 ) )
			isa::table_at ( out, state.where [ 30 ] * 2, 2, 0, isa::STUB_TABLE );

		return;

	}

	if ( ( w & 0xFC00 ) == 0x9000 || ( w & 0xD000 ) == 0x8000 ) {

		bool store = ( w & 0x0200 ) != 0;
		uint32_t low = w & 15;
		int32_t base = -1;
		int64_t step = 0;
		int64_t offset = 0;

		if ( ( w & 0xD000 ) == 0x8000 && ( w & 0xFC00 ) != 0x9000 ) {

			base = ( w & 8 ) ? 28 : 30;
			offset = static_cast < int64_t > ( ( ( w >> 8 ) & 0x20 ) | ( ( w >> 7 ) & 0x18 ) | ( w & 7 ) );

		} else if ( low == 12 || low == 13 || low == 14 ) {

			base = 26;
			step = low == 13 ? 1 : ( low == 14 ? -1 : 0 );

		} else if ( low == 9 || low == 10 ) {

			base = 28;
			step = low == 9 ? 1 : -1;

		} else if ( low == 1 || low == 2 ) {

			base = 30;
			step = low == 1 ? 1 : -1;

		}

		if ( base >= 0 ) {

			uint64_t pointer = 0;

			if ( step < 0 )
				step_pointer ( state, base, step );

			if ( pointer_value ( state, base, pointer ) )
				isa::refer ( out, cpu.data_base + ( ( pointer + static_cast < uint64_t > ( offset ) ) & 0xFFFF ), store );

			if ( step > 0 )
				step_pointer ( state, base, step );

			if ( !store )
				isa::forget ( state, d5 );

			return;

		}

		if ( !store && ( low == 0 || low == 15 ) )
			isa::forget ( state, d5 );

		return;

	}

	if ( ( w & 0xFE00 ) == 0x9600 ) {

		int32_t pair = 24 + static_cast < int32_t > ( ( w >> 4 ) & 3 ) * 2;
		int64_t k = static_cast < int64_t > ( ( ( w >> 2 ) & 0x30 ) | ( w & 15 ) );

		if ( pointer_value ( state, pair, value ) )
			step_pointer ( state, pair, ( w & 0x0100 ) ? -k : k );
		else {

			isa::forget ( state, pair );
			isa::forget ( state, pair + 1 );

		}

		return;

	}

	if ( ins.control != isa::flow::NONE )
		return;

	bool compares = ( w & 0xFC00 ) == 0x0400 || ( w & 0xFC00 ) == 0x1400 || ( w & 0xF000 ) == 0x3000;

	if ( compares )
		return;

	if ( ( w & 0xC000 ) == 0x0000 && w >= 0x0400 ) {

		isa::forget ( state, d5 );

		return;

	}

	if ( ( w & 0xE000 ) == 0x6000 ) {

		isa::forget ( state, d16 );

		return;

	}

	if ( ( w & 0xFE00 ) == 0x9400 || ( w & 0xF800 ) == 0xB000 || ( w & 0xFE08 ) == 0xF800 ) {

		isa::forget ( state, d5 );

		return;

	}

	if ( ( w & 0xFC00 ) == 0x9C00 || ( w & 0xFF00 ) == 0x0200 || ( w & 0xFF00 ) == 0x0300 ) {

		isa::forget ( state, 0 );
		isa::forget ( state, 1 );

	}

}

bool cpus::avr::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	if ( bytes [ 0 ] == 0xCF && bytes [ 1 ] == 0x93 && bytes [ 2 ] == 0xDF && bytes [ 3 ] == 0x93 )
		return true;

	if ( bytes [ 0 ] == 0xCD && bytes [ 1 ] == 0xB7 && bytes [ 2 ] == 0xDE && bytes [ 3 ] == 0xB7 )
		return true;

	return size >= 6 && bytes [ 0 ] == 0x1F && bytes [ 1 ] == 0x92 && bytes [ 2 ] == 0x0F && bytes [ 3 ] == 0x92 && bytes [ 4 ] == 0x0F && bytes [ 5 ] == 0xB6;

}

bool cpus::avr::skip_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint64_t skipped = 2;

	if ( size >= 4 && two_words ( static_cast < uint32_t > ( bytes [ 2 ] ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 8 ) ) )
		skipped = 4;

	isa::aim ( out, isa::wrap_target ( out, out.next ( ) + skipped ) );

	return true;

}
