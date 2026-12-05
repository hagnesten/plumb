#pragma once

#include "wire/decode/tree/tree.h"

namespace wire {

	bool msgpack_item ( const uint8_t* data, int32_t size, int32_t& at, int32_t depth, const wchar_t* label, decoded& out, int32_t& strings );

	bool msgpack_scalar_text ( const uint8_t* data, int32_t size, int32_t at, base::writer& text );

	bool decode_msgpack ( const uint8_t* data, int32_t size, decoded& out );

}