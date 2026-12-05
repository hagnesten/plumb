#pragma once

#include "wire/decode/tree/tree.h"

namespace wire {

	bool cbor_argument ( const uint8_t* data, int32_t size, int32_t& at, uint8_t info, uint64_t& value );

	double cbor_half ( uint16_t bits );

	bool cbor_item ( const uint8_t* data, int32_t size, int32_t& at, int32_t depth, const wchar_t* label, decoded& out, int32_t& strings, base::writer* key );

	bool decode_cbor ( const uint8_t* data, int32_t size, decoded& out );

}