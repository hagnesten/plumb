#include "inspect/entropy/entropy.h"
#include "base/math/math.h"

double inspect::shannon ( const uint8_t* data, uint64_t size ) {

	if ( !size )
		return 0.0;

	uint64_t counts [ 256 ] = { };

	for ( uint64_t i = 0; i < size; i++ )
		counts [ data [ i ] ]++;

	double total = static_cast < double > ( size );
	double result = 0.0;

	for ( uint64_t count : counts ) {

		if ( !count )
			continue;

		double p = static_cast < double > ( count ) / total;

		result -= p * static_cast < double > ( math::log ( static_cast < float > ( p ) ) );

	}

	return result * 1.4426950408889634;

}

int32_t inspect::entropy_blocks ( const uint8_t* data, uint64_t size, int32_t count, base::list < float >& out ) {

	out.clear ( );

	if ( !size || count <= 0 )
		return 0;

	if ( static_cast < uint64_t > ( count ) > size )
		count = static_cast < int32_t > ( size );

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t start = size * static_cast < uint64_t > ( i ) / static_cast < uint64_t > ( count );
		uint64_t end = size * static_cast < uint64_t > ( i + 1 ) / static_cast < uint64_t > ( count );

		out.push ( static_cast < float > ( shannon ( data + start, end - start ) ) );

	}

	return out.count ( );

}

const wchar_t* inspect::entropy_word ( double value ) {

	if ( value >= 7.2 )
		return L"compressed or encrypted";

	if ( value >= 6.0 )
		return L"code or dense data";

	if ( value >= 1.0 )
		return L"text or structured data";

	return L"mostly empty";

}
