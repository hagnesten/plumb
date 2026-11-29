#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace base {

	extern const uint16_t inflate_length_base [ 29 ];
	extern const uint8_t inflate_length_extra [ 29 ];
	extern const uint16_t inflate_distance_base [ 30 ];
	extern const uint8_t inflate_distance_extra [ 30 ];
	extern const uint8_t inflate_length_order [ 19 ];

	extern uint32_t inflate_crc_table [ 256 ];
	extern bool inflate_crc_ready;

	uint32_t inflate_reverse_bits ( uint32_t code, uint32_t length );

	struct huffman {

		uint16_t counts [ 16 ] = { };
		uint16_t symbols [ 288 ] = { };
		uint16_t fast [ 512 ] = { };

		bool build ( const uint8_t* lengths, int32_t count );

	};

	struct bit_stream {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		uint64_t bits = 0;
		uint32_t count = 0;
		uint32_t over = 0;

		void need ( uint32_t wanted );

		uint32_t take ( uint32_t wanted );

		int32_t decode ( const huffman& table );

		bool overrun ( ) const;

	};

	bool inflate ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit, uint64_t* used = nullptr );

	bool inflate_zlib ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t expected );

	uint32_t adler32 ( const uint8_t* data, uint64_t size );

	uint32_t crc32 ( const uint8_t* data, uint64_t size );

}
