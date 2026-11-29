#pragma once

#include "base/types/types.h"

namespace loader {

	bool exepack_iterated ( const uint8_t* source, uint32_t length, uint8_t* out, uint32_t room );

	void exepack_copy_words ( uint8_t* out, uint32_t at, uint32_t distance, uint32_t count );

	void exepack_move ( uint8_t* out, uint32_t at, uint32_t distance, uint32_t count );

	bool exepack_compressed ( const uint8_t* source, uint32_t length, uint8_t* out, uint32_t room );

}
