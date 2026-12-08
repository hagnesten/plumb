#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	struct decimate_entry {

		double cost = 0.0;
		int32_t from = -1;
		int32_t to = -1;
		int32_t stamp = 0;

	};

	struct decimate_result {

		int32_t triangles_before = 0;
		int32_t triangles_after = 0;
		int32_t collapses = 0;
		int32_t locked = 0;
		int32_t rejected_flips = 0;
		double max_error = 0.0;
		double mean_error = 0.0;

	};

	void quadric_add_plane ( double* quadric, const float* a, const float* b, const float* c );

	double quadric_cost ( const double* quadric, const float* point );

	void heap_push ( base::list < decimate_entry >& heap, const decimate_entry& entry );

	decimate_entry heap_pop ( base::list < decimate_entry >& heap );

	bool decimate_indices ( const float* positions, int32_t vertex_count, base::list < uint32_t >& indices, float keep, decimate_result& out );

	int32_t boundary_edge_count ( const base::list < uint32_t >& indices );

}