#include "base/inflate/inflate.h"
#include "base/utility/utility.h"

const uint16_t base::inflate_length_base [ 29 ] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
const uint8_t base::inflate_length_extra [ 29 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
const uint16_t base::inflate_distance_base [ 30 ] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
const uint8_t base::inflate_distance_extra [ 30 ] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
const uint8_t base::inflate_length_order [ 19 ] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

uint32_t base::inflate_crc_table [ 256 ];
bool base::inflate_crc_ready = false;

uint32_t base::inflate_reverse_bits ( uint32_t code, uint32_t length ) {

	uint32_t result = 0;

	for ( uint32_t i = 0; i < length; i++ ) {

		result = ( result << 1 ) | ( code & 1 );
		code >>= 1;

	}

	return result;

}

bool base::huffman::build ( const uint8_t* lengths, int32_t count ) {

	for ( int32_t i = 0; i < 16; i++ )
		counts [ i ] = 0;

	for ( int32_t i = 0; i < 512; i++ )
		fast [ i ] = 0;

	if ( count > 288 )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( lengths [ i ] > 15 )
			return false;

		counts [ lengths [ i ] ]++;

	}

	counts [ 0 ] = 0;

	int32_t left = 1;

	for ( int32_t length = 1; length < 16; length++ ) {

		left <<= 1;
		left -= counts [ length ];

		if ( left < 0 )
			return false;

	}

	uint16_t offsets [ 16 ] = { };
	uint32_t next [ 16 ] = { };

	for ( int32_t length = 1; length < 15; length++ )
		offsets [ length + 1 ] = static_cast < uint16_t > ( offsets [ length ] + counts [ length ] );

	for ( int32_t length = 1; length < 16; length++ )
		next [ length ] = ( next [ length - 1 ] + counts [ length - 1 ] ) << 1;

	for ( int32_t symbol = 0; symbol < count; symbol++ ) {

		uint32_t length = lengths [ symbol ];

		if ( !length )
			continue;

		symbols [ offsets [ length ]++ ] = static_cast < uint16_t > ( symbol );

		uint32_t code = next [ length ]++;

		if ( length > 9 )
			continue;

		uint32_t slot = inflate_reverse_bits ( code, length );

		for ( ; slot < 512; slot += 1u << length )
			fast [ slot ] = static_cast < uint16_t > ( symbol | ( length << 9 ) );

	}

	return true;

}

void base::bit_stream::need ( uint32_t wanted ) {

	while ( count < wanted ) {

		if ( at < size )
			bits |= static_cast < uint64_t > ( data [ at++ ] ) << count;
		else
			over++;

		count += 8;

	}

}

uint32_t base::bit_stream::take ( uint32_t wanted ) {

	if ( !wanted )
		return 0;

	need ( wanted );

	uint32_t value = static_cast < uint32_t > ( bits & ( ( 1ull << wanted ) - 1 ) );

	bits >>= wanted;
	count -= wanted;

	return value;

}

int32_t base::bit_stream::decode ( const huffman& table ) {

	need ( 15 );

	uint16_t entry = table.fast [ bits & 511 ];

	if ( entry ) {

		uint32_t length = entry >> 9;

		bits >>= length;
		count -= length;

		return entry & 511;

	}

	int32_t code = 0;
	int32_t first = 0;
	int32_t index = 0;

	for ( int32_t length = 1; length < 16; length++ ) {

		code |= static_cast < int32_t > ( take ( 1 ) );

		int32_t many = table.counts [ length ];

		if ( code - first < many )
			return table.symbols [ index + code - first ];

		index += many;
		first += many;
		first <<= 1;
		code <<= 1;

	}

	return -1;

}

bool base::bit_stream::overrun ( ) const {

	return static_cast < uint64_t > ( over ) * 8 > count;

}

bool base::inflate ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit, uint64_t* used ) {

	out.clear ( );

	if ( !data && size )
		return false;

	bit_stream in;

	in.data = data;
	in.size = size;

	uint64_t room = min ( limit, size * 4 + 256 );
	uint64_t made = 0;

	out.resize ( static_cast < size_t > ( room ) );

	uint8_t* buffer = out.data ( );

	auto grow = [ & ] ( uint64_t wanted ) {

		if ( wanted > limit )
			return false;

		if ( wanted <= room )
			return true;

		uint64_t fresh = min ( limit, max ( wanted, room * 2 ) );

		out.resize ( static_cast < size_t > ( fresh ) );
		buffer = out.data ( );
		room = fresh;

		return true;

	};

	huffman literals;
	huffman distances;
	bool final = false;

	while ( !final ) {

		final = in.take ( 1 ) != 0;

		uint32_t type = in.take ( 2 );

		if ( in.overrun ( ) )
			return false;

		if ( type == 0 ) {

			in.take ( in.count & 7 );

			uint32_t length = in.take ( 16 );
			uint32_t check = in.take ( 16 );

			if ( in.overrun ( ) || ( length ^ 0xFFFF ) != check || !grow ( made + length ) )
				return false;

			while ( length && in.count >= 8 ) {

				buffer [ made++ ] = static_cast < uint8_t > ( in.take ( 8 ) );
				length--;

			}

			if ( length > in.size - in.at )
				return false;

			for ( uint32_t i = 0; i < length; i++ )
				buffer [ made++ ] = in.data [ in.at++ ];

			continue;

		}

		if ( type == 1 ) {

			uint8_t lengths [ 320 ];

			for ( int32_t i = 0; i < 288; i++ )
				lengths [ i ] = static_cast < uint8_t > ( i < 144 ? 8 : ( i < 256 ? 9 : ( i < 280 ? 7 : 8 ) ) );

			for ( int32_t i = 0; i < 30; i++ )
				lengths [ 288 + i ] = 5;

			if ( !literals.build ( lengths, 288 ) || !distances.build ( lengths + 288, 30 ) )
				return false;

		} else if ( type == 2 ) {

			uint32_t literal_count = in.take ( 5 ) + 257;
			uint32_t distance_count = in.take ( 5 ) + 1;
			uint32_t length_count = in.take ( 4 ) + 4;

			if ( literal_count > 286 || distance_count > 30 )
				return false;

			uint8_t code_lengths [ 19 ] = { };

			for ( uint32_t i = 0; i < length_count; i++ )
				code_lengths [ inflate_length_order [ i ] ] = static_cast < uint8_t > ( in.take ( 3 ) );

			huffman lengths_table;

			if ( in.overrun ( ) || !lengths_table.build ( code_lengths, 19 ) )
				return false;

			uint8_t lengths [ 320 ] = { };
			uint32_t total = literal_count + distance_count;
			uint32_t filled = 0;

			while ( filled < total ) {

				int32_t symbol = in.decode ( lengths_table );

				if ( symbol < 0 || in.overrun ( ) )
					return false;

				if ( symbol < 16 ) {

					lengths [ filled++ ] = static_cast < uint8_t > ( symbol );

					continue;

				}

				uint32_t repeat = 0;
				uint8_t value = 0;

				if ( symbol == 16 ) {

					if ( !filled )
						return false;

					value = lengths [ filled - 1 ];
					repeat = 3 + in.take ( 2 );

				} else if ( symbol == 17 )
					repeat = 3 + in.take ( 3 );
				else
					repeat = 11 + in.take ( 7 );

				if ( filled + repeat > total )
					return false;

				while ( repeat-- )
					lengths [ filled++ ] = value;

			}

			if ( !lengths [ 256 ] )
				return false;

			if ( !literals.build ( lengths, static_cast < int32_t > ( literal_count ) ) || !distances.build ( lengths + literal_count, static_cast < int32_t > ( distance_count ) ) )
				return false;

		} else
			return false;

		while ( true ) {

			int32_t symbol = in.decode ( literals );

			if ( symbol < 0 || in.overrun ( ) )
				return false;

			if ( symbol < 256 ) {

				if ( made >= room && !grow ( made + 1 ) )
					return false;

				buffer [ made++ ] = static_cast < uint8_t > ( symbol );

				continue;

			}

			if ( symbol == 256 )
				break;

			symbol -= 257;

			if ( symbol >= 29 )
				return false;

			uint32_t length = inflate_length_base [ symbol ] + in.take ( inflate_length_extra [ symbol ] );
			int32_t code = in.decode ( distances );

			if ( code < 0 || code >= 30 )
				return false;

			uint64_t distance = inflate_distance_base [ code ] + in.take ( inflate_distance_extra [ code ] );

			if ( in.overrun ( ) || distance > made || !grow ( made + length ) )
				return false;

			const uint8_t* from = buffer + made - distance;
			uint8_t* to = buffer + made;

			for ( uint32_t i = 0; i < length; i++ )
				to [ i ] = from [ i ];

			made += length;

		}

	}

	if ( in.overrun ( ) )
		return false;

	if ( used )
		*used = in.at - ( in.count - in.over * 8 ) / 8;

	out.resize ( static_cast < size_t > ( made ) );

	return true;

}

uint32_t base::adler32 ( const uint8_t* data, uint64_t size ) {

	uint32_t a = 1;
	uint32_t b = 0;
	uint64_t at = 0;

	while ( at < size ) {

		uint64_t run = min ( size - at, static_cast < uint64_t > ( 5552 ) );

		for ( uint64_t i = 0; i < run; i++ ) {

			a += data [ at + i ];
			b += a;

		}

		a %= 65521;
		b %= 65521;
		at += run;

	}

	return ( b << 16 ) | a;

}

uint32_t base::crc32 ( const uint8_t* data, uint64_t size ) {

	if ( !inflate_crc_ready ) {

		for ( uint32_t i = 0; i < 256; i++ ) {

			uint32_t value = i;

			for ( int32_t k = 0; k < 8; k++ )
				value = ( value & 1 ) ? ( value >> 1 ) ^ 0xEDB88320u : value >> 1;

			inflate_crc_table [ i ] = value;

		}

		inflate_crc_ready = true;

	}

	uint32_t value = 0xFFFFFFFFu;

	for ( uint64_t i = 0; i < size; i++ )
		value = inflate_crc_table [ ( value ^ data [ i ] ) & 0xFF ] ^ ( value >> 8 );

	return value ^ 0xFFFFFFFFu;

}

bool base::inflate_zlib ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t expected ) {

	out.clear ( );

	if ( !data || size < 6 )
		return false;

	uint32_t method = data [ 0 ];
	uint32_t flags = data [ 1 ];

	if ( ( method & 15 ) != 8 || ( method >> 4 ) > 7 || ( method * 256 + flags ) % 31 || ( flags & 0x20 ) )
		return false;

	uint64_t ceiling = ( size - 2 ) * 1032 + 1024;
	uint64_t limit = min ( expected, ceiling );
	uint64_t used = 0;

	if ( !inflate ( data + 2, size - 2, out, limit, &used ) )
		return false;

	if ( out.size ( ) != expected )
		return false;

	if ( 2 + used + 4 <= size ) {

		const uint8_t* tail = data + 2 + used;
		uint32_t stored = ( static_cast < uint32_t > ( tail [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( tail [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( tail [ 2 ] ) << 8 ) | tail [ 3 ];

		if ( stored != adler32 ( out.data ( ), out.size ( ) ) )
			return false;

	}

	return true;

}
