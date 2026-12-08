#pragma once

#include "render/trace/scene/scene.h"

namespace render {

	struct trace_build_item {

		int32_t node = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct trace_ray {

		float origin [ 3 ] = { };
		float direction [ 3 ] = { };
		float inverse [ 3 ] = { };
		float limit = 1e30f;

	};

	void build_trace_bvh ( trace_scene& scene );

	void prepare_ray ( trace_ray& ray );

	bool trace_closest ( const trace_scene& scene, const trace_ray& ray, trace_hit& hit );

	bool trace_any ( const trace_scene& scene, const trace_ray& ray );

	bool check_trace_bvh ( const trace_scene& scene );

}