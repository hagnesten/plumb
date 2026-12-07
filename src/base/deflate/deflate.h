#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace base {

	struct deflate_writer {

		list < uint8_t >* out = nullptr;
		uint32_t bits = 0;
		uint32_t count = 0;

	};

	constexpr int32_t deflate_window = 32768;

	constexpr int32_t deflate_hash_size = 65536;

	constexpr int32_t deflate_chain_limit = 48;

	constexpr int32_t deflate_match_min = 3;

	constexpr int32_t deflate_match_max = 258;

	void deflate_put ( deflate_writer& writer, uint32_t value, uint32_t length );

	void deflate_code ( deflate_writer& writer, uint32_t code, uint32_t length );

	void deflate_literal ( deflate_writer& writer, uint32_t symbol );

	void deflate_match ( deflate_writer& writer, int32_t length, int32_t distance );

	void deflate_flush ( deflate_writer& writer );

	void deflate_raw ( const uint8_t* data, size_t size, list < uint8_t >& out );

	void deflate_zlib ( const uint8_t* data, size_t size, list < uint8_t >& out );

}