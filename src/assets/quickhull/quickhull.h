#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t plane_hull_limit = 160;

	constexpr int32_t support_directions = 40;

	struct hull_triangle {

		int32_t corners [ 3 ] = { };
		double normal [ 3 ] = { };
		double offset = 0.0;
		bool alive = true;
		base::list < int32_t > outside;

	};

	struct hull_face {

		base::list < int32_t > corners;
		double normal [ 3 ] = { };
		double offset = 0.0;

	};

	struct hull_result {

		base::list < int32_t > used;
		base::list < hull_face > faces;

	};

	struct hull_metrics {

		double volume = 0.0;
		double area = 0.0;
		double centroid [ 3 ] = { };
		double low [ 3 ] = { };
		double high [ 3 ] = { };
		double max_radius = 0.0;
		double min_radius = 0.0;
		double ortho [ 3 ] = { };

	};

	double hull_epsilon ( const float* points, int32_t count );

	bool plane_from ( const float* points, int32_t a, int32_t b, int32_t c, double* normal, double& offset );

	double plane_distance ( const float* points, int32_t point, const double* normal, double offset );

	bool build_quickhull ( const float* points, int32_t count, hull_result& out );

	bool hull_is_convex ( const float* points, int32_t count, const hull_result& hull, double epsilon );

	bool build_plane_hull ( const float* points, int32_t count, hull_result& out );

	bool build_flat_hull ( const float* points, int32_t count, hull_result& out );

	int32_t merge_flush_faces ( const float* points, hull_result& hull );

	bool build_hull ( const float* points, int32_t count, hull_result& out );

	constexpr double exact_hull_grid = 65536.0;

	bool build_exact_hull ( const float* points, int32_t count, hull_result& out );

	bool hull_is_closed ( const hull_result& hull );

	double hull_depth ( const float* points, int32_t point, const hull_result& hull );

	void merge_coplanar ( const float* points, const base::list < hull_triangle >& triangles, double epsilon, hull_result& out );

	void measure_hull ( const float* points, const hull_result& hull, hull_metrics& out );

}