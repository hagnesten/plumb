#pragma once

#include "wire/decode/tree/tree.h"
#include "base/json/json.h"

namespace wire {

	void json_nodes ( const json::value& item, int32_t depth, const wchar_t* label, decoded& out );

	bool decode_json ( const uint8_t* data, int32_t size, decoded& out );

}