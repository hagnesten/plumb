#pragma once

#include "base/types/types.h"

namespace loader::idb {

	uint64_t little ( const uint8_t* data, uint32_t width );

	uint64_t big ( const uint8_t* data, uint32_t width );

	struct unpacker {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		bool failed = false;

		uint8_t byte ( );

		uint32_t dw ( );

		uint32_t dd ( );

		uint64_t ea ( bool wide );

		bool done ( ) const;

	};

}
