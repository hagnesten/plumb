#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr float editor_curve_height = 112.0f;

	constexpr float editor_curve_pick = 7.0f;

	constexpr int32_t editor_curve_room = assets::particle_curve_keys;

	int32_t curve_read ( const assets::kv3_tree& tree, int32_t spline, float ( *keys ) [ 4 ], int32_t* items, int32_t room );

	void curve_store ( assets::kv3_tree& tree, const float ( *keys ) [ 4 ], const int32_t* items, int32_t count );

	void curve_smooth ( const assets::kv3_tree& tree, int32_t tangents, float ( *keys ) [ 4 ], int32_t count );

	void curve_rebuild ( assets::kv3_tree& tree, int32_t curve, const float ( *keys ) [ 4 ], int32_t count, const wchar_t* mode );

	void curve_set_pair ( assets::kv3_tree& tree, int32_t owner, const wchar_t* key, float a, float b );

}