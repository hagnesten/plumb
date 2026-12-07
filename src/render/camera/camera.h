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

	void light_matrix ( const float* direction, const float* center, float radius, float* matrix );

	void orbit_direction ( const orbit_camera& camera, float* out );

	void orbit_eye ( const orbit_camera& camera, float* eye );

	void orbit_keep_eye ( orbit_camera& camera, const float* eye );

	void orbit_fly ( orbit_camera& camera, float forward, float across, float rise );

}