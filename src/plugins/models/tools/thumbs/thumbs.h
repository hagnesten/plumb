#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t thumb_cell = 64;

	constexpr int32_t thumb_columns = 16;

	constexpr int32_t thumb_slots = thumb_columns * thumb_columns;

	constexpr int32_t thumb_atlas = thumb_cell * thumb_columns;

	void shrink_into_atlas ( const uint8_t* bgra, int32_t width, int32_t height, int32_t slot, base::list < uint8_t >& atlas );

}