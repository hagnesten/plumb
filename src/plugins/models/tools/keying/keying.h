#pragma once

#include "plugins/models/core/core.h"
#include "assets/keys/keys.h"

namespace models {

	constexpr int32_t dope_rows = 6;

	constexpr float dope_row = 20.0f;

	int32_t clip_track_of_bone ( const base::list < int32_t >& map, int32_t bone );

}