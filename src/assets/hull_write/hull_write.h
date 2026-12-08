#pragma once

#include "assets/quickhull/quickhull.h"
#include "assets/kv3_edit/kv3_edit.h"

namespace assets {

	struct half_edge {

		int32_t next = -1;
		int32_t twin = -1;
		int32_t origin = -1;
		int32_t face = -1;

	};

	struct hull_mesh {

		base::list < float > positions;
		base::list < int32_t > vertex_edges;
		base::list < half_edge > edges;
		base::list < int32_t > face_edges;
		base::list < float > planes;
		int32_t problem = 0;

	};

	bool corner_collinear ( const float* points, const hull_face& face, int32_t i );

	void drop_collinear ( const float* points, hull_result& hull );

	int32_t insert_t_junctions ( const float* points, hull_result& hull );

	void orient_faces ( const float* points, hull_result& hull );

	int32_t orient_by_neighbours ( const float* points, hull_result& hull );

	int32_t close_open_edges ( hull_result& hull );

	void prepare_hull ( const float* points, hull_result& hull );

	bool build_hull_mesh ( const float* points, const hull_result& hull, hull_mesh& out );

	void set_vector ( kv3_tree& tree, int32_t node, const double* values, int32_t count );

	void support_points ( const float* points, int32_t count, int32_t directions, base::list < float >& out );

	bool write_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count );

	bool store_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count );

	bool read_hull_mesh ( const kv3_tree& tree, int32_t hull_item, hull_mesh& out );

	bool hull_mesh_valid ( const hull_mesh& mesh );

	double hull_mesh_volume ( const hull_mesh& mesh );

}