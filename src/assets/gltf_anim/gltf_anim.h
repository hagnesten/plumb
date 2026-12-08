#pragma once

#include "assets/key_motion/key_motion.h"
#include "assets/gltf_read/gltf_read.h"

namespace assets {

	void rotation_matrix_quaternion ( const float* matrix, float* out );

	bool build_motion_glb ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < nm_transform >& poses, int32_t frames, float step, const wchar_t* name, base::list < uint8_t >& out );

	bool read_glb_motion ( const uint8_t* data, uint64_t size, int32_t animation, float step, key_motion& out, base::text& problem );

}