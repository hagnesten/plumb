#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr float curve_pane_height = 132.0f;

	constexpr float curve_pick_pixels = 7.0f;

	bool curve_values ( const assets::nm_clip_data& part, int32_t track, base::list < float >& out );

	bool curve_key_for ( const assets::nm_clip_data& base, int32_t track, int32_t frame, const float* wanted_degrees, float* key_degrees );

}