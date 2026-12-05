#pragma once

#include "base/types/types.h"
#include "base/text/text.h"

namespace wire {

	bool read_varint ( const uint8_t* data, int32_t size, int32_t& at, uint64_t& value );

	bool read_tag ( const uint8_t* data, int32_t size, int32_t& at, int32_t& field, int32_t& kind );

	bool read_span ( const uint8_t* data, int32_t size, int32_t& at, int32_t& start, int32_t& length );

	bool skip_field ( const uint8_t* data, int32_t size, int32_t& at, int32_t kind );

	void text_from_utf8 ( const uint8_t* data, int32_t length, base::text& out );

	bool valid_utf8 ( const uint8_t* data, int32_t length );

	uint16_t load_u16 ( const uint8_t* data, bool big );

	uint32_t load_u32 ( const uint8_t* data, bool big );

	uint64_t load_u64 ( const uint8_t* data, bool big );

}