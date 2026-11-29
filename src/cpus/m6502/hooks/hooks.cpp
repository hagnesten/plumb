#include "cpus/m6502/hooks/hooks.h"
#include "cpus/m6502/table/table.h"

const isa::description* cpus::m6502::variant ( const isa::description& cpu, uint8_t state ) {

	switch ( state & ( WIDE_ACCUMULATOR | WIDE_REGISTERS ) ) {

		case WIDE_ACCUMULATOR:
			return &wide_a;

		case WIDE_REGISTERS:
			return &wide_x;

		case WIDE_ACCUMULATOR | WIDE_REGISTERS:
			return &native;

		default:
			return &wide;

	}

}

uint8_t cpus::m6502::advance ( const isa::description& cpu, const isa::instruction& ins, uint8_t state ) {

	uint32_t op = ins.units [ 0 ];
	uint32_t value = ins.count > 1 ? ins.units [ 1 ] : 0;

	switch ( op ) {

		case 0xC2:

			if ( value & 0x20 )
				state |= WIDE_ACCUMULATOR;

			if ( value & 0x10 )
				state |= WIDE_REGISTERS;

			return state;

		case 0xE2:

			if ( value & 0x20 )
				state &= static_cast < uint8_t > ( ~WIDE_ACCUMULATOR );

			if ( value & 0x10 )
				state &= static_cast < uint8_t > ( ~WIDE_REGISTERS );

			return state;

		case 0xFB:
			return static_cast < uint8_t > ( state & ~( WIDE_ACCUMULATOR | WIDE_REGISTERS ) );

		case 0x08:
			return static_cast < uint8_t > ( ( state & 3 ) | ( ( state & 3 ) << 2 ) | SAVED );

		case 0x28:

			if ( state & SAVED )
				return static_cast < uint8_t > ( ( state >> 2 ) & 3 );

			return state;

		default:
			return state;

	}

}

bool cpus::m6502::pointer_jump ( const isa::tracked& state, uint64_t address, isa::insight& out ) {

	int32_t low = isa::cell_find ( state, address );
	int32_t high = isa::cell_find ( state, address + 1 );
	uint64_t one = 0;
	uint64_t two = 0;

	if ( low < 0 || high < 0 )
		return false;

	if ( isa::holding ( state, low, one ) && isa::holding ( state, high, two ) ) {

		isa::land ( out, ( one & 0xFF ) | ( ( two & 0xFF ) << 8 ) );

		return true;

	}

	if ( state.form [ low ] != isa::held::ENTRY || state.form [ high ] != isa::held::ENTRY )
		return false;

	one = state.where [ low ];
	two = state.where [ high ];

	if ( two == one + 1 )
		isa::table_at ( out, one, 2, 0, isa::POINTER_TABLE );
	else {

		isa::table_at ( out, one, 1, 0, isa::SPLIT_TABLE );
		out.second = two;

	}

	return true;

}

void cpus::m6502::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t op = ins.units [ 0 ];
	uint64_t low = ins.length > 1 ? ins.units [ 1 ] : 0;
	uint64_t word = low | ( ins.length > 2 ? static_cast < uint64_t > ( ins.units [ 2 ] ) << 8 : 0 );
	uint64_t value = 0;

	switch ( op ) {

		case 0xA9:
		case 0xA2:
		case 0xA0:
			isa::hold ( state, op == 0xA9 ? 0 : ( op == 0xA2 ? 1 : 2 ), word );
			return;

		case 0xBD:
		case 0xB9:
		case 0xB5:
		case 0xBE:
		case 0xBC: {

			int32_t index = op == 0xB9 || op == 0xBE ? 2 : 1;
			int32_t to = op == 0xBE ? 1 : ( op == 0xBC ? 2 : 0 );
			uint64_t base = op == 0xB5 ? low : word;

			if ( isa::holding ( state, index, value ) ) {

				isa::refer ( out, ( base + value ) & 0xFFFF, false );
				isa::forget ( state, to );

			} else
				isa::entry_of ( state, to, base, 1 );

			return;

		}

		case 0xA5:
		case 0xAD:
		case 0xA6:
		case 0xAE:
		case 0xA4:
		case 0xAC: {

			int32_t to = op == 0xA5 || op == 0xAD ? 0 : ( op == 0xA6 || op == 0xAE ? 1 : 2 );
			int32_t slot = isa::cell_find ( state, op == 0xA5 || op == 0xA6 || op == 0xA4 ? low : word );

			if ( slot >= 0 )
				isa::copy_reg ( state, to, slot );
			else
				isa::forget ( state, to );

			return;

		}

		case 0x85:
		case 0x8D:
			isa::cell_store ( state, op == 0x85 ? low : word, 0 );
			return;

		case 0x86:
		case 0x8E:
			isa::cell_store ( state, op == 0x86 ? low : word, 1 );
			return;

		case 0x84:
		case 0x8C:
			isa::cell_store ( state, op == 0x84 ? low : word, 2 );
			return;

		case 0x64:
		case 0x9C:
			isa::hold ( state, 23, 0 );
			isa::cell_store ( state, op == 0x64 ? low : word, 23 );
			isa::forget ( state, 23 );
			return;

		case 0xAA:
			isa::copy_reg ( state, 1, 0 );
			return;

		case 0xA8:
			isa::copy_reg ( state, 2, 0 );
			return;

		case 0x8A:
			isa::copy_reg ( state, 0, 1 );
			return;

		case 0x98:
			isa::copy_reg ( state, 0, 2 );
			return;

		case 0x9B:
			isa::copy_reg ( state, 2, 1 );
			return;

		case 0xBB:
			isa::copy_reg ( state, 1, 2 );
			return;

		case 0xE8:
		case 0xCA:
		case 0xC8:
		case 0x88:
		case 0x1A:
		case 0x3A: {

			int32_t reg = op == 0xE8 || op == 0xCA ? 1 : ( op == 0xC8 || op == 0x88 ? 2 : 0 );
			bool up = op == 0xE8 || op == 0xC8 || op == 0x1A;

			if ( isa::holding ( state, reg, value ) )
				isa::hold ( state, reg, ( up ? value + 1 : value - 1 ) & 0xFFFF );
			else
				isa::forget ( state, reg );

			return;

		}

		case 0x6C:

			if ( !pointer_jump ( state, word, out ) && isa::cell_find ( state, word ) < 0 )
				isa::refer ( out, word, false );

			return;

		case 0x7C:
			isa::table_at ( out, word, 2, 0, isa::POINTER_TABLE );
			return;

		case 0x68:
		case 0x0A:
		case 0x2A:
		case 0x4A:
		case 0x6A:
		case 0xEB:
		case 0x7B:
		case 0x3B:
			isa::forget ( state, 0 );
			return;

		case 0xBA:
		case 0xFA:
			isa::forget ( state, 1 );
			return;

		case 0x7A:
			isa::forget ( state, 2 );
			return;

		default:
			break;

	}

	uint32_t group = op >> 5;
	uint32_t kind = op & 3;
	uint32_t shape = ( op >> 2 ) & 7;

	if ( kind == 1 && group != 4 && group != 6 )
		isa::forget ( state, 0 );

	if ( kind == 3 && ( cpu.mode & NATIVE ) && group != 4 && group != 6 )
		isa::forget ( state, 0 );

	if ( ( kind == 2 && shape != 2 && group != 4 && group != 5 ) || op == 0x04 || op == 0x0C || op == 0x14 || op == 0x1C ) {

		int32_t slot = isa::cell_find ( state, ins.length == 2 ? low : word );

		if ( slot >= 0 ) {

			isa::forget ( state, slot );
			state.cells &= ~( 1u << slot );

		}

	}

	if ( op == 0x20 || op == 0x22 || op == 0xFC ) {

		isa::forget ( state, 0 );
		isa::forget ( state, 1 );
		isa::forget ( state, 2 );

	}

}

bool cpus::m6502::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( !( cpu.mode & NATIVE ) || size < 3 )
		return false;

	if ( bytes [ 0 ] == 0x08 && ( bytes [ 1 ] == 0xC2 || bytes [ 1 ] == 0xE2 ) )
		return true;

	if ( bytes [ 0 ] == 0x8B && bytes [ 1 ] == 0x4B && bytes [ 2 ] == 0xAB )
		return true;

	return bytes [ 0 ] == 0x0B && bytes [ 1 ] == 0x3B;

}
