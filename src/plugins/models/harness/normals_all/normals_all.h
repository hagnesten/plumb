#pragma once

#include "plugins/api/api.h"

namespace harness {

	constexpr int32_t normal_format_slots = 64;

	struct normal_tally {

		int64_t vertices = 0;
		int64_t agree = 0;
		int64_t flipped = 0;
		int64_t exact = 0;
		int64_t equivalent = 0;
		int64_t orthogonal = 0;
		int64_t outside = 0;
		double dot_total = 0.0;

	};

	bool model_normals_all_mode ( plugin::host& owner );

}