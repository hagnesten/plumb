#pragma once

#include "plugins/models/core/core.h"
#include "render/trace/film/film.h"

namespace models {

	constexpr int32_t studio_size_limit = 4096;

	constexpr int32_t studio_sample_limit = 4096;

	constexpr int32_t studio_frame_limit = 1800;

	constexpr int32_t studio_texture_limit = 2048;

	constexpr int32_t studio_fps = 30;

	struct studio_finish {

		base::text match;
		float roughness = 0.6f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float tint [ 3 ] = { 1.0f, 1.0f, 1.0f };
		base::text image;
		base::text normal;

	};

	void parse_studio_finishes ( const wchar_t* text, base::list < studio_finish >& out );

	bool load_studio_png ( const wchar_t* path, int32_t& width, int32_t& height, base::list < uint8_t >& rgba );

	void studio_light ( render::trace_scene& scene, const float* center, const float* from, float width, float height, const float* color, float irradiance );

	bool studio_self_test ( base::writer& report );

}