#pragma once

#include "base/types/types.h"

namespace loader::dwarf {

	constexpr uint64_t string_limit = 1 << 16;

	struct cursor {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		bool big = false;
		bool failed = false;

		cursor ( ) = default;

		cursor ( const uint8_t* bytes, uint64_t length, uint64_t start, bool big_endian ) : data ( bytes ), size ( length ), at ( start ), big ( big_endian ) {

			if ( start > length ) {

				at = length;
				failed = true;

			}

		}

		bool left ( uint64_t count ) const {

			return !failed && at <= size && size - at >= count;

		}

		bool done ( ) const {

			return failed || at >= size;

		}

		uint8_t u8 ( ) {

			if ( at >= size ) {

				failed = true;

				return 0;

			}

			return data [ at++ ];

		}

		uint64_t uleb ( ) {

			uint64_t value = 0;
			uint32_t shift = 0;

			while ( true ) {

				if ( at >= size ) {

					failed = true;

					return 0;

				}

				uint8_t byte = data [ at++ ];

				if ( shift < 64 )
					value |= static_cast < uint64_t > ( byte & 0x7F ) << shift;

				shift += 7;

				if ( !( byte & 0x80 ) )
					return value;

			}

		}

		uint16_t u16 ( );

		uint32_t u24 ( );

		uint32_t u32 ( );

		uint64_t u64 ( );

		uint64_t sized ( uint32_t bytes );

		int64_t sleb ( );

		bool skip ( uint64_t count );

		const uint8_t* take ( uint64_t count );

		const uint8_t* cstring ( uint64_t& length );

	};

	const uint8_t* section_string ( const uint8_t* data, uint64_t size, uint64_t offset, uint64_t& length );

}
