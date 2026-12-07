#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr float editor_gradient_height = 20.0f;

	constexpr float editor_stop_marker = 10.0f;

	constexpr int32_t editor_gradient_slices = 72;

	constexpr int32_t editor_stop_room = 32;

	int32_t gradient_read ( const assets::kv3_tree& tree, int32_t stops, float ( *out ) [ 4 ], int32_t* items, int32_t room );

	void gradient_color ( const float ( *stops ) [ 4 ], int32_t count, float t, float* out );

	int32_t gradient_add_stop ( assets::kv3_tree& tree, int32_t stops, float position, const float* rgb );

	void gradient_store_color ( assets::kv3_tree& tree, int32_t stop, const double* rgb );

}