#pragma once

#include "plugins/models/core/core.h"
#include "assets/weights/weights.h"
#include "assets/mesh_edit/mesh_edit.h"

namespace models {

	enum class weight_op : int32_t {

		ADD,
		SUBTRACT,
		SET,
		SMOOTH,
		NORMALIZE,
		MIRROR,
		AUTO,
		TRANSFER,

	};

	extern const wchar_t* const weight_op_names [ 8 ];

	struct point_grid {

		float low [ 3 ] = { };
		float cell = 1.0f;
		int32_t size = 1;
		base::list < int32_t > heads;
		base::list < int32_t > next;
		base::list < int32_t > points;

	};

	void read_mesh_weights ( const assets::model_mesh& mesh, base::list < assets::vertex_weights >& out );

	int32_t mirror_bone ( const assets::model_mesh& mesh, int32_t bone );

	int32_t mirror_axis ( const assets::model_mesh& mesh );

	void build_point_grid ( const assets::model_mesh& mesh, const base::list < int32_t >& points, point_grid& out );

	int32_t grid_cell ( const point_grid& grid, const float* position, int32_t* coordinates );

	int32_t nearest_point ( const assets::model_mesh& mesh, const point_grid& grid, const float* position, int32_t prefer );

	void auto_weights ( const assets::model_mesh& mesh, const float* position, assets::vertex_weights& out );

	bool compute_weight_op ( const assets::model_mesh& mesh, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, weight_op op, int32_t bone, float amount, int32_t source_mesh, base::list < assets::vertex_weights >& values );

	int32_t write_weights_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const base::list < assets::vertex_weights >& values, doc_history::doc_step* step );

}