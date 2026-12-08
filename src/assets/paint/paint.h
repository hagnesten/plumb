#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "render/trace/scene/scene.h"

namespace assets {

	constexpr int32_t paint_size_limit = 4096;

	constexpr int32_t paint_dilate_passes = 6;

	constexpr int32_t paint_name_limit = 16;

	struct paint_canvas {

		int32_t size = 0;
		base::list < float > color;
		base::list < float > position;
		base::list < float > normal;
		base::list < int32_t > bone;
		base::list < uint8_t > covered;
		base::list < float > mask;
		base::list < float > base;
		base::list < float > height;
		base::text material;
		int32_t texels = 0;

	};

	struct paint_bone {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };

	};

	struct paint_surface {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < int32_t > bones;
		base::list < uint32_t > triangles;

	};

	struct paint_report {

		int32_t ops = 0;
		int32_t texels = 0;
		int32_t painted = 0;

	};

	struct paint_job {

		paint_canvas* canvas = nullptr;
		const render::trace_scene* scene = nullptr;
		int32_t rays = 16;
		float reach = 6.0f;
		float strength = 0.7f;
		base::list < float >* out = nullptr;
		long next_row = 0;

	};

	bool build_paint_canvas ( const paint_surface& surface, int32_t size, paint_canvas& out );

	void set_paint_base ( paint_canvas& canvas, const uint8_t* rgba, int32_t width, int32_t height );

	int32_t paint_bone_index ( const base::list < paint_bone >& bones, const wchar_t* name );

	bool paint_bone_matches ( const base::list < paint_bone >& bones, int32_t bone, const wchar_t* pattern, bool descendants );

	float paint_noise ( float x, float y, float z );

	float paint_fbm ( const float* p, float scale, int32_t octaves );

	float paint_pattern ( const wchar_t* kind, const float* p, const float* n, float scale, float width );

	uint32_t paint_ao_worker ( void* argument );

	void paint_ao_rows ( paint_job& job );

	void bake_paint_occlusion ( paint_canvas& canvas, const render::trace_scene& scene, int32_t rays, float reach, base::list < float >& out );

	bool run_paint_spec ( const wchar_t* text, const base::list < paint_bone >& bones, const render::trace_scene* scene, paint_canvas& canvas, paint_report& report, base::list < base::text >& saves, base::text& problem );

	void paint_canvas_rgba ( const paint_canvas& canvas, base::list < uint8_t >& rgba );

	void paint_canvas_bgra ( const paint_canvas& canvas, base::list < uint8_t >& bgra );

	bool paint_canvas_normals ( const paint_canvas& canvas, base::list < uint8_t >& rgba );

}