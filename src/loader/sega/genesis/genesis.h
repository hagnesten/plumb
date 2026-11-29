#pragma once

#include "loader/binary/binary.h"

namespace loader {

	extern const wchar_t* const genesis_vectors [ 64 ];

	bool genesis_header ( const uint8_t* data, uint64_t size );

	bool genesis_parse ( binary& file );

}
