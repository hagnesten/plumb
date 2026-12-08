#pragma once

#include "assets/nm_anim/nm_anim.h"
#include "assets/gltf_read/gltf_read.h"

namespace assets {

	struct gltf_motion {

		base::list < base::text > names;
		base::list < int32_t > parents;
		base::list < nm_transform > poses;
		int32_t frames = 0;
		int32_t channels = 0;
		int32_t animations = 0;
		float duration = 0.0f;

	};

	struct gltf_channel {

		int32_t node = -1;
		int32_t path = 0;
		int32_t mode = 0;
		base::list < float > times;
		base::list < float > values;
		int32_t width = 0;

	};

	constexpr int32_t gltf_path_translation = 1;

	constexpr int32_t gltf_path_rotation = 2;

	constexpr int32_t gltf_path_scale = 3;

	constexpr int32_t gltf_mode_linear = 0;

	constexpr int32_t gltf_mode_step = 1;

	constexpr int32_t gltf_mode_cubic = 2;

	constexpr int32_t gltf_frame_limit = 20000;

	void rotation_matrix_quaternion ( const float* matrix, float* out );

	void sample_gltf_channel ( const gltf_channel& channel, float time, float* out );

	bool build_motion_glb ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < nm_transform >& poses, int32_t frames, float step, const wchar_t* name, base::list < uint8_t >& out );

	bool read_glb_motion ( const uint8_t* data, uint64_t size, int32_t animation, float step, gltf_motion& out, base::text& problem );

}