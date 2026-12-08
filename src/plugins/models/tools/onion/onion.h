#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t onion_count_limit = 4;

	void onion_frames ( int32_t current, int32_t frames, int32_t step, int32_t count, bool loops, base::list < int32_t >& out );

}