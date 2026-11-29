#include "cil/decoder/decoder.h"

uint32_t cil::read16 ( const uint8_t* bytes ) {

	return static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );

}

uint32_t cil::read32 ( const uint8_t* bytes ) {

	return read16 ( bytes ) | ( read16 ( bytes + 2 ) << 16 );

}

uint64_t cil::read64 ( const uint8_t* bytes ) {

	return static_cast < uint64_t > ( read32 ( bytes ) ) | ( static_cast < uint64_t > ( read32 ( bytes + 4 ) ) << 32 );

}

bool cil::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;

	if ( !bytes || !size )
		return false;

	const opcode* entry = nullptr;
	size_t at = 1;

	if ( bytes [ 0 ] == 0xFE ) {

		if ( size < 2 || bytes [ 1 ] >= 32 )
			return false;

		entry = &two_byte [ bytes [ 1 ] ];
		out.code = static_cast < uint16_t > ( 0xFE00 | bytes [ 1 ] );
		at = 2;

	} else {

		entry = &one_byte [ bytes [ 0 ] ];
		out.code = bytes [ 0 ];

	}

	if ( !entry->name )
		return false;

	size_t width = 0;

	switch ( entry->kind ) {

		case operand::BRANCH8:
		case operand::INT8:
		case operand::UINT8:
		case operand::VAR8:
			width = 1;
			break;

		case operand::VAR16:
			width = 2;
			break;

		case operand::BRANCH32:
		case operand::INT32:
		case operand::REAL4:
		case operand::METHOD:
		case operand::FIELD:
		case operand::TYPE:
		case operand::TOKEN:
		case operand::STRING:
		case operand::SIGNATURE:
		case operand::SWITCH:
			width = 4;
			break;

		case operand::INT64:
		case operand::REAL8:
			width = 8;
			break;

		default:
			break;

	}

	if ( at + width > size )
		return false;

	const uint8_t* body = bytes + at;

	switch ( entry->kind ) {

		case operand::BRANCH8:
		case operand::INT8:
			out.value = static_cast < int8_t > ( body [ 0 ] );
			break;

		case operand::UINT8:
		case operand::VAR8:
			out.value = body [ 0 ];
			break;

		case operand::VAR16:
			out.value = read16 ( body );
			break;

		case operand::BRANCH32:
		case operand::INT32:
			out.value = static_cast < int32_t > ( read32 ( body ) );
			break;

		case operand::INT64:
			out.value = static_cast < int64_t > ( read64 ( body ) );
			break;

		case operand::REAL4:
			out.real = static_cast < double > ( __builtin_bit_cast ( float, read32 ( body ) ) );
			break;

		case operand::REAL8:
			out.real = __builtin_bit_cast ( double, read64 ( body ) );
			break;

		case operand::METHOD:
		case operand::FIELD:
		case operand::TYPE:
		case operand::TOKEN:
		case operand::STRING:
		case operand::SIGNATURE:
			out.token = read32 ( body );
			break;

		case operand::SWITCH: {

			uint32_t count = read32 ( body );

			if ( count > ( size - at - 4 ) / 4 )
				return false;

			out.cases = count;
			out.table = body + 4;
			width += static_cast < size_t > ( count ) * 4;

			break;

		}

		default:
			break;

	}

	out.length = static_cast < uint32_t > ( at + width );
	out.name = entry->name;
	out.kind = entry->kind;
	out.control = entry->control;

	return true;

}
