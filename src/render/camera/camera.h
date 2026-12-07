#pragma once

#include "base/types/types.h"

namespace render {

	struct orbit_camera {

		float yaw = 0.6f;
		float pitch = 0.3f;
		float distance = 100.0f;
		float center [ 3 ] = { };
		float field = 0.75f;

	};

	void multiply_matrix ( const float* a, const float* b, float* out );

	void orbit_matrix ( const orbit_camera& camera, float aspect, float near_plane, float far_plane, float* matrix, float* eye );

}