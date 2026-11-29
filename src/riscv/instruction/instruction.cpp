#include "riscv/instruction/instruction.h"

uint32_t riscv::pair_field ( uint32_t code, int32_t low, int32_t width ) {

	return ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t riscv::pair_signed_field ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

uint64_t riscv::instruction::target ( ) const {

	if ( control == flow::NONE )
		return 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}

bool riscv::instruction::direct ( ) const {

	if ( control == flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return true;

	}

	return false;

}

bool riscv::instruction::memory_target ( uint64_t& result ) const {

	if ( control != flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL ) {

			result = static_cast < uint64_t > ( operands [ i ].value );

			return true;

		}

	}

	return false;

}

bool riscv::pair_target ( const instruction& high, const instruction& low, uint64_t& result ) {

	if ( !high.valid ( ) || !low.valid ( ) )
		return false;

	uint32_t first = high.base;
	uint32_t second = low.base;
	uint32_t opcode = pair_field ( first, 0, 7 );
	uint32_t rd = pair_field ( first, 7, 5 );

	if ( ( opcode != 0x17 && opcode != 0x37 ) || !rd )
		return false;

	int64_t upper = pair_signed_field ( first & 0xFFFFF000u, 32 );
	uint64_t page = opcode == 0x17 ? high.address + static_cast < uint64_t > ( upper ) : static_cast < uint64_t > ( upper );
	uint32_t kind_code = pair_field ( second, 0, 7 );
	uint32_t funct3 = pair_field ( second, 12, 3 );
	int64_t lower = 0;

	if ( pair_field ( second, 15, 5 ) != rd )
		return false;

	switch ( kind_code ) {

		case 0x13:

			if ( funct3 != 0 )
				return false;

			lower = pair_signed_field ( second >> 20, 12 );

			break;

		case 0x1B:

			if ( funct3 != 0 || opcode != 0x37 )
				return false;

			lower = pair_signed_field ( second >> 20, 12 );
			result = static_cast < uint64_t > ( pair_signed_field ( ( page + static_cast < uint64_t > ( lower ) ) & 0xFFFFFFFFull, 32 ) );

			return true;

		case 0x07:

			if ( funct3 < 1 || funct3 > 4 )
				return false;

			lower = pair_signed_field ( second >> 20, 12 );

			break;

		case 0x03:
		case 0x67:
			lower = pair_signed_field ( second >> 20, 12 );

			break;

		case 0x27:

			if ( funct3 < 1 || funct3 > 4 )
				return false;

			lower = pair_signed_field ( ( ( second >> 25 ) << 5 ) | pair_field ( second, 7, 5 ), 12 );

			break;

		case 0x23:
			lower = pair_signed_field ( ( ( second >> 25 ) << 5 ) | pair_field ( second, 7, 5 ), 12 );

			break;

		default:
			return false;

	}

	result = page + static_cast < uint64_t > ( lower );

	if ( high.xlen == 32 )
		result &= 0xFFFFFFFFull;

	return true;

}
