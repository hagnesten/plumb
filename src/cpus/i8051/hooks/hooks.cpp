#include "cpus/i8051/hooks/hooks.h"
#include "cpus/i8051/table/table.h"

void cpus::i8051::put_direct ( isa::text_line& out, uint32_t address ) {

	const char* name = address >= 0x80 && address < 0x100 ? special_names [ address - 0x80 ] : nullptr;

	if ( name )
		out.put ( name );
	else
		isa::put_hex ( out, address );

}

void cpus::i8051::put_bit ( isa::text_line& out, uint32_t address ) {

	if ( address < 0x80 )
		isa::put_hex ( out, 0x20 + ( address >> 3 ) );
	else
		put_direct ( out, address & 0xF8 );

	out.put ( L'.' );
	isa::put_decimal ( out, address & 7 );

}

void cpus::i8051::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t op = ins.units [ 0 ];
	uint64_t value = 0;
	uint64_t index = 0;
	uint64_t pointer = 0;
	bool known = isa::holding ( state, 1, pointer );

	switch ( op ) {

		case 0x90:
			isa::hold ( state, 1, ( static_cast < uint64_t > ( ins.units [ 1 ] ) << 8 ) | ins.units [ 2 ] );
			return;

		case 0xA3:

			if ( known )
				isa::hold ( state, 1, ( pointer + 1 ) & 0xFFFF );

			return;

		case 0x74:
			isa::hold ( state, 0, ins.units [ 1 ] );
			isa::forget ( state, 2 );
			return;

		case 0x75:

			if ( ins.units [ 1 ] == 0xF0 )
				isa::hold ( state, 3, ins.units [ 2 ] );
			else if ( ins.units [ 1 ] == 0xE0 )
				isa::hold ( state, 0, ins.units [ 2 ] );
			else if ( ins.units [ 1 ] == 0x82 || ins.units [ 1 ] == 0x83 )
				isa::forget ( state, 1 );

			return;

		case 0x23:
		case 0x33:

			if ( isa::holding ( state, 0, value ) )
				isa::hold ( state, 0, ( value << 1 ) & 0xFF );
			else {

				isa::forget ( state, 0 );
				isa::hold ( state, 2, 2 );

			}

			return;

		case 0x25:

			if ( ins.units [ 1 ] == 0xE0 && !isa::holding ( state, 0, value ) ) {

				isa::forget ( state, 0 );
				isa::hold ( state, 2, 2 );

				return;

			}

			isa::forget ( state, 0 );

			return;

		case 0xA4:

			if ( isa::holding ( state, 3, value ) && !isa::holding ( state, 0, index ) )
				isa::hold ( state, 2, value );

			isa::forget ( state, 0 );
			isa::forget ( state, 3 );

			return;

		case 0x93:

			if ( known )
				isa::refer ( out, ( pointer + ( isa::holding ( state, 0, index ) ? index : 0 ) ) & 0xFFFF, false );

			isa::forget ( state, 0 );

			return;

		case 0x83:
			isa::refer ( out, ( ins.address + 1 + ( isa::holding ( state, 0, index ) ? index : 0 ) ) & 0xFFFF, false );
			isa::forget ( state, 0 );
			return;

		case 0x73:

			if ( !known )
				return;

			if ( isa::holding ( state, 0, index ) )
				isa::land ( out, ( pointer + index ) & 0xFFFF );
			else
				isa::table_at ( out, pointer, static_cast < uint8_t > ( isa::holding ( state, 2, value ) && value == 3 ? 3 : 2 ), 0, isa::STUB_TABLE );

			return;

		default:
			break;

	}

	if ( ins.control == isa::flow::CALL ) {

		isa::forget ( state, 0 );
		isa::forget ( state, 1 );
		isa::forget ( state, 2 );
		isa::forget ( state, 3 );

		return;

	}

	char first [ 24 ] = { };

	if ( isa::operand_count ( ins ) > 0 )
		isa::operand_narrow ( ins, 0, first, 24 );

	if ( isa::same_name ( first, "a" ) || isa::same_name ( first, "acc" ) || op == 0xE4 || op == 0xF4 || op == 0xC4 || op == 0xD4 )
		isa::forget ( state, 0 );

	if ( isa::same_name ( first, "dptr" ) || isa::same_name ( first, "dpl" ) || isa::same_name ( first, "dph" ) )
		isa::forget ( state, 1 );

	if ( isa::same_name ( first, "b" ) || isa::same_name ( first, "ab" ) )
		isa::forget ( state, 3 );

}

bool cpus::i8051::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 || bytes [ 0 ] != 0xC0 || bytes [ 2 ] != 0xC0 )
		return false;

	return ( bytes [ 1 ] == 0xE0 && ( bytes [ 3 ] == 0xD0 || bytes [ 3 ] == 0xF0 || bytes [ 3 ] == 0x82 ) ) || ( bytes [ 1 ] == 0x82 && bytes [ 3 ] == 0x83 ) || ( bytes [ 1 ] == 0xD0 && bytes [ 3 ] == 0xE0 );

}

bool cpus::i8051::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	uint32_t address = static_cast < uint32_t > ( value ) & 0xFF;

	if ( variant == 2 )
		put_bit ( out, address );
	else
		put_direct ( out, address );

	return true;

}
