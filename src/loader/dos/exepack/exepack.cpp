#include "loader/dos/exepack/exepack.h"

bool loader::exepack_iterated ( const uint8_t* source, uint32_t length, uint8_t* out, uint32_t room ) {

	uint32_t at = 0;
	uint32_t written = 0;

	while ( at + 4 <= length ) {

		uint32_t count = static_cast < uint32_t > ( source [ at ] ) | ( static_cast < uint32_t > ( source [ at + 1 ] ) << 8 );
		uint32_t size = static_cast < uint32_t > ( source [ at + 2 ] ) | ( static_cast < uint32_t > ( source [ at + 3 ] ) << 8 );

		at += 4;

		if ( !count )
			break;

		if ( at + size > length || static_cast < uint64_t > ( count ) * size > room - written )
			return false;

		for ( uint32_t k = 0; k < count; k++ ) {

			for ( uint32_t b = 0; b < size; b++ )
				out [ written++ ] = source [ at + b ];

		}

		at += size;

	}

	while ( written < room )
		out [ written++ ] = 0;

	return true;

}

void loader::exepack_copy_words ( uint8_t* out, uint32_t at, uint32_t distance, uint32_t count ) {

	uint32_t from = at - distance;

	if ( count & 1 ) {

		out [ at++ ] = out [ from++ ];
		count--;

	}

	if ( distance < 4 ) {

		for ( ; count; count -= 2, at += 2, from += 2 ) {

			uint8_t low = out [ from ];
			uint8_t high = out [ from + 1 ];

			out [ at ] = low;
			out [ at + 1 ] = high;

		}

		return;

	}

	if ( count & 2 ) {

		uint8_t low = out [ from ];
		uint8_t high = out [ from + 1 ];

		out [ at ] = low;
		out [ at + 1 ] = high;
		at += 2;
		from += 2;
		count -= 2;

	}

	for ( ; count; count -= 4, at += 4, from += 4 ) {

		uint8_t a = out [ from ];
		uint8_t b = out [ from + 1 ];
		uint8_t c = out [ from + 2 ];
		uint8_t d = out [ from + 3 ];

		out [ at ] = a;
		out [ at + 1 ] = b;
		out [ at + 2 ] = c;
		out [ at + 3 ] = d;

	}

}

void loader::exepack_move ( uint8_t* out, uint32_t at, uint32_t distance, uint32_t count ) {

	if ( distance >= count ) {

		for ( uint32_t i = 0; i < count; i++ )
			out [ at + i ] = out [ at - distance + i ];

		return;

	}

	for ( uint32_t i = count; i > 0; i-- )
		out [ at + i - 1 ] = out [ at - distance + i - 1 ];

}

bool loader::exepack_compressed ( const uint8_t* source, uint32_t length, uint8_t* out, uint32_t room ) {

	uint32_t at = 0;
	uint32_t written = 0;

	while ( at < length ) {

		uint8_t lead = source [ at ];

		switch ( lead & 3 ) {

			case 0: {

				if ( lead ) {

					uint32_t size = lead >> 2;

					if ( at + 1 + size > length || size > room - written )
						return false;

					for ( uint32_t i = 0; i < size; i++ )
						out [ written++ ] = source [ at + 1 + i ];

					at += 1 + size;

					break;

				}

				if ( at + 2 > length )
					return false;

				uint32_t size = source [ at + 1 ];

				if ( !size ) {

					at = length;

					break;

				}

				if ( at + 3 > length || size > room - written )
					return false;

				for ( uint32_t i = 0; i < size; i++ )
					out [ written++ ] = source [ at + 2 ];

				at += 3;

				break;

			}

			case 1: {

				if ( at + 2 > length )
					return false;

				uint32_t distance = ( static_cast < uint32_t > ( source [ at + 1 ] ) << 1 ) | ( lead >> 7 );
				uint32_t literal = ( lead >> 2 ) & 3;
				uint32_t copy = ( ( lead >> 4 ) & 7 ) + 3;

				at += 2;

				if ( at + literal > length || literal > room - written )
					return false;

				for ( uint32_t i = 0; i < literal; i++ )
					out [ written++ ] = source [ at + i ];

				at += literal;

				if ( distance > written || copy > room - written )
					return false;

				exepack_move ( out, written, distance, copy );
				written += copy;

				break;

			}

			case 2: {

				if ( at + 2 > length )
					return false;

				uint32_t distance = ( static_cast < uint32_t > ( source [ at + 1 ] ) << 4 ) | ( lead >> 4 );
				uint32_t copy = ( ( lead >> 2 ) & 3 ) + 3;

				at += 2;

				if ( distance > written || copy > room - written )
					return false;

				exepack_copy_words ( out, written, distance, copy );
				written += copy;

				break;

			}

			default: {

				if ( at + 3 > length )
					return false;

				uint32_t literal = ( lead >> 2 ) & 15;
				uint32_t copy = ( static_cast < uint32_t > ( source [ at + 1 ] & 15 ) << 2 ) | ( lead >> 6 );
				uint32_t distance = ( static_cast < uint32_t > ( source [ at + 2 ] ) << 4 ) | ( source [ at + 1 ] >> 4 );

				at += 3;

				if ( at + literal > length || literal > room - written )
					return false;

				for ( uint32_t i = 0; i < literal; i++ )
					out [ written++ ] = source [ at + i ];

				at += literal;

				if ( distance > written || copy > room - written )
					return false;

				exepack_copy_words ( out, written, distance, copy );
				written += copy;

				break;

			}

		}

	}

	while ( written < room )
		out [ written++ ] = 0;

	return true;

}
