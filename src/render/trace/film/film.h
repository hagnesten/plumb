#pragma once

#include "render/trace/shade/shade.h"

namespace render {

	constexpr int32_t trace_thread_limit = 64;

	constexpr int32_t trace_denoise_passes = 5;

	constexpr float trace_vignette = 0.22f;

	struct trace_buffers {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > color;
		base::list < float > albedo;
		base::list < float > normal;
		base::list < float > depth;

	};

	struct trace_job {

		const trace_scene* scene = nullptr;
		const trace_settings* settings = nullptr;
		const trace_camera* camera = nullptr;
		trace_buffers* buffers = nullptr;
		long next_row = 0;

	};

	uint32_t trace_worker ( void* argument );

	void trace_rows ( trace_job& job );

	bool trace_image ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers );

	void denoise_trace ( trace_buffers& buffers );

	float aces_curve ( float value );

	void tonemap_trace ( const trace_buffers& buffers, float exposure, base::list < uint8_t >& bgra );

	bool render_trace ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, base::list < uint8_t >& bgra );

}