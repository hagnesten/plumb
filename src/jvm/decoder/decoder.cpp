#include "jvm/decoder/decoder.h"

uint32_t jvm::read16 ( const uint8_t* bytes ) {

	return ( static_cast < uint32_t > ( bytes [ 0 ] ) << 8 ) | bytes [ 1 ];

}

uint32_t jvm::read32 ( const uint8_t* bytes ) {

	return ( read16 ( bytes ) << 16 ) | read16 ( bytes + 2 );

}

bool jvm::decode ( const uint8_t* bytes, size_t size, uint64_t address, uint64_t origin, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.origin = origin;

	if ( !bytes || !size || address < origin )
		return false;

	const opcode& entry = opcodes [ bytes [ 0 ] ];

	if ( !entry.name )
		return false;

	out.code = bytes [ 0 ];

	size_t length = 1;

	switch ( entry.kind ) {

		case operand::INT8:
		case operand::POOL8:
		case operand::LOCAL:
		case operand::ARRAY:
			length = 2;
			break;

		case operand::INT16:
		case operand::POOL16:
		case operand::INCREMENT:
		case operand::BRANCH16:
			length = 3;
			break;

		case operand::DIMENSIONS:
			length = 4;
			break;

		case operand::BRANCH32:
		case operand::POOL_COUNT:
		case operand::DYNAMIC:
			length = 5;
			break;

		default:
			break;

	}

	if ( length > size )
		return false;

	switch ( entry.kind ) {

		case operand::INT8:
			out.value = static_cast < int8_t > ( bytes [ 1 ] );
			break;

		case operand::INT16:
			out.value = static_cast < int16_t > ( read16 ( bytes + 1 ) );
			break;

		case operand::POOL8:
		case operand::LOCAL:
			out.index = bytes [ 1 ];
			break;

		case operand::ARRAY:
			out.value = bytes [ 1 ];
			break;

		case operand::POOL16:
			out.index = read16 ( bytes + 1 );
			break;

		case operand::INCREMENT:
			out.index = bytes [ 1 ];
			out.value = static_cast < int8_t > ( bytes [ 2 ] );
			break;

		case operand::BRANCH16:
			out.value = static_cast < int16_t > ( read16 ( bytes + 1 ) );
			break;

		case operand::BRANCH32:
			out.value = static_cast < int32_t > ( read32 ( bytes + 1 ) );
			break;

		case operand::POOL_COUNT:
		case operand::DIMENSIONS:
			out.index = read16 ( bytes + 1 );
			out.value = bytes [ 3 ];
			break;

		case operand::DYNAMIC:
			out.index = read16 ( bytes + 1 );
			break;

		case operand::WIDE: {

			if ( size < 4 )
				return false;

			const opcode& inner = opcodes [ bytes [ 1 ] ];
			uint8_t code = bytes [ 1 ];
			bool local = ( code >= 0x15 && code <= 0x19 ) || ( code >= 0x36 && code <= 0x3A ) || code == 0xA9;

			if ( code == 0x84 ) {

				if ( size < 6 )
					return false;

				out.index = read16 ( bytes + 2 );
				out.value = static_cast < int16_t > ( read16 ( bytes + 4 ) );
				length = 6;

			} else if ( local ) {

				out.index = read16 ( bytes + 2 );
				length = 4;

			} else
				return false;

			out.wide = true;
			out.code = code;
			out.length = static_cast < uint32_t > ( length );
			out.name = inner.name;
			out.kind = inner.kind;
			out.control = inner.control;

			return true;

		}

		case operand::TABLE:
		case operand::LOOKUP: {

			uint64_t position = address - origin + 1;
			size_t pad = static_cast < size_t > ( ( 4 - position % 4 ) % 4 );
			size_t head = 1 + pad + ( entry.kind == operand::TABLE ? 12 : 8 );

			if ( head > size )
				return false;

			const uint8_t* at = bytes + 1 + pad;

			out.fallback = static_cast < int32_t > ( read32 ( at ) );

			uint64_t count = 0;
			uint64_t stride = 4;

			if ( entry.kind == operand::TABLE ) {

				out.low = static_cast < int32_t > ( read32 ( at + 4 ) );
				out.high = static_cast < int32_t > ( read32 ( at + 8 ) );

				if ( out.high < out.low )
					return false;

				count = static_cast < uint64_t > ( static_cast < int64_t > ( out.high ) - out.low ) + 1;

			} else {

				int32_t pairs = static_cast < int32_t > ( read32 ( at + 4 ) );

				if ( pairs < 0 )
					return false;

				count = static_cast < uint64_t > ( pairs );
				stride = 8;

			}

			if ( count > ( size - head ) / stride )
				return false;

			out.cases = static_cast < uint32_t > ( count );
			out.table = bytes + head;
			length = head + static_cast < size_t > ( count * stride );

			break;

		}

		default:
			break;

	}

	out.length = static_cast < uint32_t > ( length );
	out.name = entry.name;
	out.kind = entry.kind;
	out.control = entry.control;

	return true;

}
