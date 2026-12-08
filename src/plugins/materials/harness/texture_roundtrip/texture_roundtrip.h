#pragma once

#include "plugins/api/api.h"
#include "assets/texture/texture.h"

namespace harness {

	constexpr double texture_psnr_floor = 38.0;

	struct texture_gate_totals {

		int32_t files = 0;
		int32_t considered = 0;
		int32_t missing = 0;
		int32_t no_layout = 0;
		int32_t not_flat = 0;
		int32_t not_decoded = 0;
		int32_t too_large = 0;
		int32_t decoded = 0;
		int32_t rgba_written = 0;
		int32_t rgba_exact = 0;
		int32_t mips_checked = 0;
		int32_t mips_exact = 0;
		int32_t bc7_tested = 0;
		int32_t bc7_decoded = 0;
		int32_t bc7_below = 0;
		int32_t bc7_skipped_large = 0;
		double bc7_psnr_sum = 0.0;
		double bc7_psnr_low = 0.0;
		double bc7_squared = 0.0;
		double bc7_samples = 0.0;
		double rgba_seconds = 0.0;
		double bc7_seconds = 0.0;
		int64_t pixels = 0;

	};

	bool texture_layout_matches ( const uint8_t* data, uint64_t size, int32_t format, int32_t width, int32_t height, int32_t mips, assets::vtex_layout& layout );

	bool texture_roundtrip_mode ( plugin::host& owner );

}