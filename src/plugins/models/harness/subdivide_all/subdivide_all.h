#pragma once

#include "plugins/api/api.h"

namespace harness {

	constexpr int32_t subdivide_triangle_cap = 40000;

	bool model_subdivide_all_mode ( plugin::host& owner );

	int32_t welded_open_edges ( const float* positions, int32_t count, const base::list < uint32_t >& triangles );

}