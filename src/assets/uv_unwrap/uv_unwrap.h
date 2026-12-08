#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	struct uv_unwrap_result {

		base::list < int32_t > sources;
		base::list < float > positions;
		base::list < uint32_t > triangles;
		base::list < float > uvs;
		int32_t charts = 0;
		int32_t seam_vertices = 0;
		float used_area = 0.0f;

	};

	struct uv_chart_box {

		int32_t chart = 0;
		float width = 0.0f;
		float height = 0.0f;
		float x = 0.0f;
		float y = 0.0f;

	};

	int32_t face_axis ( const float* a, const float* b, const float* c );

	int32_t find_root ( base::list < int32_t >& parents, int32_t at );

	void shelf_pack ( base::list < uv_chart_box >& boxes, float margin, float& extent );

	bool unwrap_box ( const float* positions, int32_t vertex_count, const base::list < uint32_t >& triangles, float margin, uv_unwrap_result& out );

	int32_t count_uv_seams ( const float* positions, const float* uvs, int32_t vertex_count );

}