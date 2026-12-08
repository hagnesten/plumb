#pragma once

#include "plugins/models/core/core.h"
#include "assets/phys_mesh/phys_mesh.h"

namespace models {

	constexpr int32_t capsule_ring_segments = 16;

	constexpr int32_t physics_mesh_line_limit = 20000;

	bool tree_vector ( const assets::kv3_tree& tree, int32_t node, const wchar_t* key, float* out );

	void push_overlay_box ( base::list < float >& lines, const float* world, const float* low, const float* high, render::color tint );

	void push_overlay_capsule ( base::list < float >& lines, const float* world, const float* a, const float* b, float radius, render::color tint );

	bool push_overlay_hull ( base::list < float >& lines, const float* world, const base::list < uint8_t >& positions, const base::list < uint8_t >& edges, render::color tint );

	const base::list < uint8_t >* tree_blob ( const assets::kv3_tree& tree, int32_t node, const wchar_t* key );

}