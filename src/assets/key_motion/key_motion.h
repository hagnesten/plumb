#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	struct key_channel {

		int32_t node = -1;
		int32_t path = 0;
		int32_t mode = 0;
		base::list < float > times;
		base::list < float > values;
		int32_t width = 0;

	};

	struct key_motion {

		base::list < base::text > names;
		base::list < int32_t > parents;
		base::list < nm_transform > poses;
		int32_t frames = 0;
		int32_t channels = 0;
		int32_t animations = 0;
		float duration = 0.0f;

	};

	constexpr int32_t key_path_translation = 1;

	constexpr int32_t key_path_rotation = 2;

	constexpr int32_t key_path_scale = 3;

	constexpr int32_t key_mode_linear = 0;

	constexpr int32_t key_mode_step = 1;

	constexpr int32_t key_mode_cubic = 2;

	constexpr int32_t key_frame_limit = 20000;

	constexpr float key_time_snap = 0.00006f;

	void sample_key_channel ( const key_channel& channel, float time, float* out );

	bool bake_key_motion ( const base::list < nm_transform >& rest, const base::list < key_channel >& channels, float step, key_motion& out, base::text& problem );

}