#include "base/leb/leb.h"

bool base::read_unsigned ( const uint8_t* data, uint64_t size, uint64_t& at, uint64_t& value, int32_t bits ) {

	value = 0;

	int32_t limit = ( bits + 6 ) / 7;

	for ( int32_t shift = 0, step = 0; step < limit; step++, shift += 7 ) {

		if ( at >= size )
			return false;

		uint8_t piece = data [ at++ ];

		value |= static_cast < uint64_t > ( piece & 0x7F ) << shift;

		if ( !( piece & 0x80 ) ) {

			if ( bits < 64 && ( value >> bits ) )
				return false;

			return true;

		}

	}

	return false;

}

bool base::read_signed ( const uint8_t* data, uint64_t size, uint64_t& at, int64_t& value, int32_t bits ) {

	uint64_t result = 0;
	int32_t limit = ( bits + 6 ) / 7;
	int32_t shift = 0;

	for ( int32_t step = 0; step < limit; step++ ) {

		if ( at >= size )
			return false;

		uint8_t piece = data [ at++ ];

		result |= static_cast < uint64_t > ( piece & 0x7F ) << shift;
		shift += 7;

		if ( !( piece & 0x80 ) ) {

			if ( shift < 64 && ( piece & 0x40 ) )
				result |= ~0ull << shift;

			value = static_cast < int64_t > ( result );

			return true;

		}

	}

	return false;

}

bool base::read_u32 ( const uint8_t* data, uint64_t size, uint64_t& at, uint32_t& value ) {

	uint64_t wide = 0;

	if ( !read_unsigned ( data, size, at, wide, 32 ) )
		return false;

	value = static_cast < uint32_t > ( wide );

	return true;

}
