#pragma once

#include "wire/decode/tree/tree.h"

namespace wire {

	bool bson_document ( const uint8_t* data, int32_t size, int32_t offset, int32_t depth, bool array, const wchar_t* label, decoded& out );

	bool decode_bson ( const uint8_t* data, int32_t size, decoded& out );

}