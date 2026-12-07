#include "base/deflate/deflate.h"
#include "base/inflate/inflate.h"

void base::deflate_put ( deflate_writer& writer, uint32_t value, uint32_t length ) {

	for ( uint32_t i = 0; i < length; i++ ) {

		writer.bits |= ( ( value >> i ) & 1u ) << writer.count;
		writer.count++;

		if ( writer.count == 8 ) {

			writer.out->push ( static_cast < uint8_t > ( writer.bits ) );
			writer.bits = 0;
			writer.count = 0;

		}

	}

}

void base::deflate_code ( deflate_writer& writer, uint32_t code, uint32_t length ) {

	deflate_put ( writer, inflate_reverse_bits ( code, length ), length );

}

void base::deflate_literal ( deflate_writer& writer, uint32_t symbol ) {

	if ( symbol <= 143 )
		deflate_code ( writer, 0x30u + symbol, 8 );
	else if ( symbol <= 255 )
		deflate_code ( writer, 0x190u + symbol - 144u, 9 );
	else if ( symbol <= 279 )
		deflate_code ( writer, symbol - 256u, 7 );
	else
		deflate_code ( writer, 0xC0u + symbol - 280u, 8 );

}

void base::deflate_match ( deflate_writer& writer, int32_t length, int32_t distance ) {

	int32_t code = 28;

	while ( code > 0 && inflate_length_base [ code ] > length )
		code--;

	deflate_literal ( writer, static_cast < uint32_t > ( 257 + code ) );
	deflate_put ( writer, static_cast < uint32_t > ( length - inflate_length_base [ code ] ), inflate_length_extra [ code ] );

	int32_t place = 29;

	while ( place > 0 && inflate_distance_base [ place ] > distance )
		place--;

	deflate_code ( writer, static_cast < uint32_t > ( place ), 5 );
	deflate_put ( writer, static_cast < uint32_t > ( distance - inflate_distance_base [ place ] ), inflate_distance_extra [ place ] );

}

void base::deflate_flush ( deflate_writer& writer ) {

	if ( writer.count > 0 )
		writer.out->push ( static_cast < uint8_t > ( writer.bits ) );

	writer.bits = 0;
	writer.count = 0;

}

void base::deflate_raw ( const uint8_t* data, size_t size, list < uint8_t >& out ) {

	deflate_writer writer;
	list < int32_t > head;
	list < int32_t > chain;

	writer.out = &out;
	head.fill ( deflate_hash_size, -1 );
	chain.fill ( deflate_window, -1 );
	deflate_put ( writer, 1, 1 );
	deflate_put ( writer, 1, 2 );

	auto hash_at = [ & ] ( size_t at ) {

		return static_cast < int32_t > ( ( ( static_cast < uint32_t > ( data [ at ] ) << 16 ) ^ ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) ^ data [ at + 2 ] ) * 2654435761u >> 16 ) & ( deflate_hash_size - 1 );

	};

	auto remember = [ & ] ( size_t at ) {

		if ( at + 2 >= size )
			return;

		int32_t key = hash_at ( at );

		chain [ static_cast < size_t > ( at ) & ( deflate_window - 1 ) ] = head [ static_cast < size_t > ( key ) ];
		head [ static_cast < size_t > ( key ) ] = static_cast < int32_t > ( at );

	};

	size_t at = 0;

	while ( at < size ) {

		int32_t best_length = 0;
		int32_t best_distance = 0;

		if ( at + 2 < size ) {

			int32_t candidate = head [ static_cast < size_t > ( hash_at ( at ) ) ];
			int32_t steps = 0;
			int32_t room = static_cast < int32_t > ( size - at < deflate_match_max ? size - at : deflate_match_max );

			while ( candidate >= 0 && steps < deflate_chain_limit && static_cast < int32_t > ( at ) - candidate <= deflate_window ) {

				int32_t length = 0;

				while ( length < room && data [ static_cast < size_t > ( candidate ) + static_cast < size_t > ( length ) ] == data [ at + static_cast < size_t > ( length ) ] )
					length++;

				if ( length > best_length ) {

					best_length = length;
					best_distance = static_cast < int32_t > ( at ) - candidate;

					if ( length == room )
						break;

				}

				int32_t next = chain [ static_cast < size_t > ( candidate ) & ( deflate_window - 1 ) ];

				if ( next >= candidate )
					break;

				candidate = next;
				steps++;

			}

		}

		if ( best_length >= deflate_match_min ) {

			deflate_match ( writer, best_length, best_distance );

			for ( int32_t k = 0; k < best_length; k++ )
				remember ( at + static_cast < size_t > ( k ) );

			at += static_cast < size_t > ( best_length );

		} else {

			deflate_literal ( writer, data [ at ] );
			remember ( at );
			at++;

		}

	}

	deflate_literal ( writer, 256 );
	deflate_flush ( writer );

}

void base::deflate_zlib ( const uint8_t* data, size_t size, list < uint8_t >& out ) {

	out.clear ( );
	out.push ( 0x78 );
	out.push ( 0x01 );

	list < uint8_t > body;

	deflate_raw ( data, size, body );

	for ( uint8_t value : body )
		out.push ( value );

	uint32_t adler = adler32 ( data, size );

	out.push ( static_cast < uint8_t > ( adler >> 24 ) );
	out.push ( static_cast < uint8_t > ( adler >> 16 ) );
	out.push ( static_cast < uint8_t > ( adler >> 8 ) );
	out.push ( static_cast < uint8_t > ( adler ) );

}