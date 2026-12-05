#include "base/lzma/lzma.h"

void base::lzma_range::normalize ( ) {

	if ( range < ( 1u << 24 ) ) {

		range <<= 8;
		code = ( code << 8 ) | ( at < size ? data [ at ] : 0 );

		if ( at++ >= size )
			broken = true;

	}

}

uint32_t base::lzma_range::bit ( uint16_t& probability ) {

	uint32_t bound = ( range >> 11 ) * probability;
	uint32_t value = 0;

	if ( code < bound ) {

		range = bound;
		probability = static_cast < uint16_t > ( probability + ( ( 2048 - probability ) >> 5 ) );

	} else {

		range -= bound;
		code -= bound;
		probability = static_cast < uint16_t > ( probability - ( probability >> 5 ) );
		value = 1;

	}

	normalize ( );

	return value;

}

uint32_t base::lzma_range::direct ( int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		range >>= 1;

		uint32_t take = code >= range ? 1 : 0;

		if ( take )
			code -= range;

		value = ( value << 1 ) | take;
		normalize ( );

	}

	return value;

}

uint32_t base::lzma_range::tree ( uint16_t* probabilities, int32_t bits ) {

	uint32_t m = 1;

	for ( int32_t i = 0; i < bits; i++ )
		m = ( m << 1 ) | bit ( probabilities [ m ] );

	return m - ( 1u << bits );

}

uint32_t base::lzma_range::reverse ( uint16_t* probabilities, int32_t bits ) {

	uint32_t m = 1;
	uint32_t symbol = 0;

	for ( int32_t i = 0; i < bits; i++ ) {

		uint32_t value = bit ( probabilities [ m ] );

		m = ( m << 1 ) | value;
		symbol |= value << i;

	}

	return symbol;

}

void base::lzma_length::reset ( ) {

	choice = 1024;
	choice2 = 1024;

	for ( int32_t i = 0; i < 16; i++ ) {

		for ( int32_t k = 0; k < 8; k++ ) {

			low [ i ] [ k ] = 1024;
			middle [ i ] [ k ] = 1024;

		}

	}

	for ( int32_t i = 0; i < 256; i++ )
		high [ i ] = 1024;

}

uint32_t base::lzma_length::decode ( lzma_range& coder, uint32_t state ) {

	if ( !coder.bit ( choice ) )
		return coder.tree ( low [ state ], 3 );

	if ( !coder.bit ( choice2 ) )
		return 8 + coder.tree ( middle [ state ], 3 );

	return 16 + coder.tree ( high, 8 );

}

bool base::lzma_decode ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit ) {

	out.clear ( );

	if ( !data || size < 18 || data [ 0 ] >= 9 * 5 * 5 )
		return false;

	uint32_t properties = data [ 0 ];
	uint32_t lc = properties % 9;
	uint32_t lp = ( properties / 9 ) % 5;
	uint32_t pb = properties / 45;
	uint64_t expected = 0;

	for ( int32_t i = 0; i < 8; i++ )
		expected |= static_cast < uint64_t > ( data [ 5 + i ] ) << ( i * 8 );

	bool sized = expected != ~0ull;

	if ( sized && expected > limit )
		return false;

	if ( lc + lp > 8 )
		return false;

	list < uint16_t > literals;
	uint32_t literal_count = 0x300u << ( lc + lp );

	literals.resize ( literal_count );

	for ( uint32_t i = 0; i < literal_count; i++ )
		literals [ i ] = 1024;

	uint16_t is_match [ 12 ] [ 16 ];
	uint16_t is_rep [ 12 ];
	uint16_t is_rep0 [ 12 ];
	uint16_t is_rep1 [ 12 ];
	uint16_t is_rep2 [ 12 ];
	uint16_t is_rep0_long [ 12 ] [ 16 ];
	uint16_t slots [ 4 ] [ 64 ];
	uint16_t special [ 115 ];
	uint16_t align [ 16 ];
	lzma_length match_length;
	lzma_length rep_length;

	for ( int32_t s = 0; s < 12; s++ ) {

		is_rep [ s ] = is_rep0 [ s ] = is_rep1 [ s ] = is_rep2 [ s ] = 1024;

		for ( int32_t p = 0; p < 16; p++ )
			is_match [ s ] [ p ] = is_rep0_long [ s ] [ p ] = 1024;

	}

	for ( int32_t s = 0; s < 4; s++ ) {

		for ( int32_t k = 0; k < 64; k++ )
			slots [ s ] [ k ] = 1024;

	}

	for ( int32_t k = 0; k < 115; k++ )
		special [ k ] = 1024;

	for ( int32_t k = 0; k < 16; k++ )
		align [ k ] = 1024;

	match_length.reset ( );
	rep_length.reset ( );

	lzma_range coder;

	coder.data = data + 13;
	coder.size = size - 13;

	if ( coder.data [ 0 ] )
		return false;

	for ( int32_t i = 1; i < 5; i++ )
		coder.code = ( coder.code << 8 ) | coder.data [ i ];

	coder.at = 5;

	if ( sized )
		out.reserve ( static_cast < size_t > ( expected ) );

	uint32_t state = 0;
	uint32_t rep0 = 0;
	uint32_t rep1 = 0;
	uint32_t rep2 = 0;
	uint32_t rep3 = 0;
	uint32_t pos_mask = ( 1u << pb ) - 1;
	uint32_t literal_mask = ( 1u << lp ) - 1;

	while ( !sized || out.size ( ) < expected ) {

		if ( coder.broken || out.size ( ) > limit )
			return false;

		uint64_t position = out.size ( );
		uint32_t pos_state = static_cast < uint32_t > ( position ) & pos_mask;

		if ( !coder.bit ( is_match [ state ] [ pos_state ] ) ) {

			uint32_t previous = position ? out [ static_cast < size_t > ( position - 1 ) ] : 0;
			uint32_t literal_state = ( ( static_cast < uint32_t > ( position ) & literal_mask ) << lc ) + ( previous >> ( 8 - lc ) );
			uint16_t* probabilities = literals.data ( ) + 0x300 * literal_state;
			uint32_t symbol = 1;

			if ( state >= 7 ) {

				if ( rep0 >= position )
					return false;

				uint32_t match_byte = out [ static_cast < size_t > ( position - rep0 - 1 ) ];

				while ( symbol < 0x100 ) {

					uint32_t match_bit = ( match_byte >> 7 ) & 1;

					match_byte <<= 1;

					uint32_t value = coder.bit ( probabilities [ 0x100 + ( match_bit << 8 ) + symbol ] );

					symbol = ( symbol << 1 ) | value;

					if ( match_bit != value )
						break;

				}

			}

			while ( symbol < 0x100 )
				symbol = ( symbol << 1 ) | coder.bit ( probabilities [ symbol ] );

			out.push ( static_cast < uint8_t > ( symbol ) );
			state = state < 4 ? 0 : ( state < 10 ? state - 3 : state - 6 );

			continue;

		}

		uint32_t length = 0;

		if ( coder.bit ( is_rep [ state ] ) ) {

			if ( !position )
				return false;

			if ( !coder.bit ( is_rep0 [ state ] ) ) {

				if ( !coder.bit ( is_rep0_long [ state ] [ pos_state ] ) ) {

					state = state < 7 ? 9 : 11;

					if ( rep0 >= position )
						return false;

					out.push ( out [ static_cast < size_t > ( position - rep0 - 1 ) ] );

					continue;

				}

			} else {

				uint32_t distance = 0;

				if ( !coder.bit ( is_rep1 [ state ] ) )
					distance = rep1;
				else {

					if ( !coder.bit ( is_rep2 [ state ] ) )
						distance = rep2;
					else {

						distance = rep3;
						rep3 = rep2;

					}

					rep2 = rep1;

				}

				rep1 = rep0;
				rep0 = distance;

			}

			length = rep_length.decode ( coder, pos_state );
			state = state < 7 ? 8 : 11;

		} else {

			rep3 = rep2;
			rep2 = rep1;
			rep1 = rep0;
			length = match_length.decode ( coder, pos_state );
			state = state < 7 ? 7 : 10;

			uint32_t slot = coder.tree ( slots [ length < 4 ? length : 3 ], 6 );

			if ( slot < 4 )
				rep0 = slot;
			else {

				int32_t direct_bits = static_cast < int32_t > ( ( slot >> 1 ) - 1 );
				uint32_t distance = ( 2 | ( slot & 1 ) ) << direct_bits;

				if ( slot < 14 )
					distance += coder.reverse ( special + distance - slot - 1, direct_bits );
				else {

					distance += coder.direct ( direct_bits - 4 ) << 4;
					distance += coder.reverse ( align, 4 );

				}

				rep0 = distance;

			}

			if ( rep0 == 0xFFFFFFFFu )
				break;

			if ( rep0 >= position )
				return false;

		}

		uint32_t copy = length + 2;

		for ( uint32_t i = 0; i < copy; i++ ) {

			if ( sized && out.size ( ) >= expected )
				break;

			out.push ( out [ static_cast < size_t > ( out.size ( ) - rep0 - 1 ) ] );

		}

	}

	return !coder.broken && ( !sized || out.size ( ) == expected );

}