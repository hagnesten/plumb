#pragma once

#include "wire/decode/guess/guess.h"

namespace wire {

	bool http_start ( const uint8_t* data, int32_t size );

	bool header_is ( const uint8_t* line, int32_t length, const char* name, int32_t& value_at );

	bool dechunk ( const uint8_t* data, int32_t size, base::list < uint8_t >& out );

	bool decode_http ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out );

}