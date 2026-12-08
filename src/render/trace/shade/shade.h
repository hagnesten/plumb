#pragma once

#include "render/trace/bvh/bvh.h"
#include "base/random/random.h"

namespace render {

	constexpr float trace_offset = 0.01f;

	constexpr float trace_firefly = 24.0f;

	struct trace_sample_out {

		float radiance [ 3 ] = { };
		float albedo [ 3 ] = { };
		float normal [ 3 ] = { };
		float depth = 0.0f;
		bool background = true;

	};

	bool surface_at ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, trace_surface& out );

	void environment ( const trace_settings& settings, const float* direction, float* out );

	float lobe_luminance ( const float* c );

	void evaluate_bsdf ( const trace_surface& surface, const float* wo, const float* wi, float* value, float& pdf );

	bool sample_bsdf ( const trace_surface& surface, const float* wo, base::random& random, float* wi, float* weight );

	void direct_light ( const trace_scene& scene, const trace_surface& surface, const float* wo, base::random& random, float* out );

	void camera_ray ( const trace_camera& camera, const trace_settings& settings, float x, float y, trace_ray& ray );

	void trace_path ( const trace_scene& scene, const trace_settings& settings, trace_ray ray, base::random& random, trace_sample_out& out );

}