#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	constexpr int32_t trace_leaf_limit = 4;

	constexpr int32_t trace_bins = 16;

	constexpr int32_t trace_stack_limit = 64;

	constexpr float trace_far = 1e30f;

	struct trace_texture {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > texels;

	};

	struct trace_material {

		float color [ 3 ] = { 0.8f, 0.8f, 0.8f };
		float emission [ 3 ] = { };
		float roughness = 0.6f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		int32_t texture = -1;
		int32_t normal = -1;
		int32_t normal_mode = 0;
		bool cutout = false;

	};

	struct trace_light {

		float corner [ 3 ] = { };
		float edge_u [ 3 ] = { };
		float edge_v [ 3 ] = { };
		float radiance [ 3 ] = { };

	};

	struct trace_camera {

		float eye [ 3 ] = { };
		float target [ 3 ] = { };
		float up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float field = 0.6f;

	};

	struct trace_settings {

		int32_t width = 640;
		int32_t height = 360;
		int32_t samples = 64;
		int32_t bounces = 4;
		int32_t threads = 0;
		uint64_t seed = 1;
		float exposure = 1.0f;
		bool ground = true;
		float ground_height = 0.0f;
		float ground_center [ 2 ] = { };
		float ground_radius = 200.0f;
		float ground_color [ 3 ] = { 0.18f, 0.18f, 0.19f };
		float ground_roughness = 0.35f;
		float sky_top [ 3 ] = { 0.06f, 0.06f, 0.07f };
		float sky_horizon [ 3 ] = { 0.16f, 0.16f, 0.17f };
		float background [ 3 ] = { 0.11f, 0.11f, 0.12f };
		bool denoise = true;

	};

	struct trace_node {

		float low [ 3 ] = { };
		int32_t start = 0;
		float high [ 3 ] = { };
		int32_t count = 0;

	};

	struct trace_hit {

		float distance = 0.0f;
		int32_t triangle = -1;
		float u = 0.0f;
		float v = 0.0f;

	};

	struct trace_scene {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > indices;
		base::list < int32_t > triangle_materials;
		base::list < trace_material > materials;
		base::list < trace_texture > textures;
		base::list < trace_light > lights;
		base::list < trace_node > nodes;
		base::list < int32_t > order;
		base::list < float > packed;

	};

	struct trace_surface {

		float point [ 3 ] = { };
		float normal [ 3 ] = { };
		float geometric [ 3 ] = { };
		float albedo [ 3 ] = { };
		float emission [ 3 ] = { };
		float roughness = 0.5f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float fade = 0.0f;
		bool floor = false;

	};

	int32_t add_trace_texture ( trace_scene& scene, const uint8_t* rgba, int32_t width, int32_t height, bool linear = false );

	void decode_trace_normal ( const float* texel, int32_t mode, float* out );

	void sample_trace_texture ( const trace_texture& texture, float u, float v, float* rgba );

	float srgb_to_linear ( float value );

	float linear_to_srgb ( float value );

	int32_t trace_triangle_count ( const trace_scene& scene );

	void trace_bounds ( const trace_scene& scene, float* low, float* high );

}