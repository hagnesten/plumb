#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace base {

	struct lzma_range {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		uint32_t range = 0xFFFFFFFFu;
		uint32_t code = 0;
		bool broken = false;

		void normalize ( );

		uint32_t bit ( uint16_t& probability );

		uint32_t direct ( int32_t count );

		uint32_t tree ( uint16_t* probabilities, int32_t bits );

		uint32_t reverse ( uint16_t* probabilities, int32_t bits );

	};

	struct lzma_length {

		uint16_t choice = 1024;
		uint16_t choice2 = 1024;
		uint16_t low [ 16 ] [ 8 ];
		uint16_t middle [ 16 ] [ 8 ];
		uint16_t high [ 256 ];

		void reset ( );

		uint32_t decode ( lzma_range& coder, uint32_t state );

	};

	bool lzma_decode ( const uint8_t* data, uint64_t size, list < uint8_t >& out, uint64_t limit );

}