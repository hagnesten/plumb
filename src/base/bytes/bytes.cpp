#include "base/bytes/bytes.h"

int64_t base::find_bytes ( const uint8_t* data, uint64_t size, const uint8_t* needle, uint64_t length, uint64_t start ) {

	if ( !length || length > size || start > size - length )
		return -1;

	uint8_t first = needle [ 0 ];
	uint64_t last = size - length;

	for ( uint64_t i = start; i <= last; i++ ) {

		if ( data [ i ] != first )
			continue;

		uint64_t k = 1;

		while ( k < length && data [ i + k ] == needle [ k ] )
			k++;

		if ( k == length )
			return static_cast < int64_t > ( i );

	}

	return -1;

}

int64_t base::find_text ( const uint8_t* data, uint64_t size, const char* text, uint64_t start ) {

	uint64_t length = 0;

	while ( text [ length ] )
		length++;

	return find_bytes ( data, size, reinterpret_cast < const uint8_t* > ( text ), length, start );

}

uint8_t base::fold_byte ( uint8_t value ) {

	return value >= 'A' && value <= 'Z' ? static_cast < uint8_t > ( value + 32 ) : value;

}
