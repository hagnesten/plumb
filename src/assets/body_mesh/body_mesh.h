#pragma once

#include "assets/mesh_import/mesh_import.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr int32_t body_capsule = 0;

	constexpr int32_t body_sphere = 1;

	constexpr int32_t body_box = 2;

	constexpr int32_t body_ellipsoid = 3;

	constexpr int32_t body_ring = 4;

	constexpr int32_t body_cell_limit = 48000000;

	constexpr int32_t body_shape_limit = 4096;

	constexpr float body_far = 1e30f;

	struct body_shape {

		int32_t kind = body_capsule;
		int32_t bone = -1;
		float a [ 3 ] = { };
		float b [ 3 ] = { };
		float r0 = 1.0f;
		float r1 = 1.0f;
		float size [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float axis [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float round = 0.0f;
		float blend = -1.0f;
		float frame [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		bool framed = false;
		bool cut = false;

	};

	struct body_bone {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };

	};

	struct body_options {

		float cell = 0.7f;
		float blend = 1.2f;
		float falloff = 1.6f;
		int32_t smooth = 2;

	};

	struct body_report {

		int32_t shapes = 0;
		int32_t cells = 0;
		int32_t vertices = 0;
		int32_t triangles = 0;
		int32_t bones = 0;
		float worst_surface = 0.0f;

	};

	void body_bones_from_mesh ( const model_mesh& mesh, base::list < body_bone >& out );

	int32_t body_bone_index ( const base::list < body_bone >& bones, const wchar_t* name );

	float body_shape_distance ( const body_shape& shape, const float* p );

	void body_shape_bounds ( const body_shape& shape, float extra, float* low, float* high );

	bool set_body_frame ( body_shape& shape, const float* x_axis, const float* y_axis );

	float body_distance ( const base::list < body_shape >& shapes, const body_options& options, const float* p );

	void auto_body_shapes ( const model_mesh& mesh, const base::list < body_bone >& bones, float scale, base::list < body_shape >& out );

	bool parse_body_spec ( const wchar_t* text, const model_mesh& mesh, const base::list < body_bone >& bones, base::list < body_shape >& shapes, body_options& options, base::text& problem );

	bool build_body_mesh ( const base::list < body_shape >& shapes, const base::list < body_bone >& bones, const body_options& options, import_mesh& out, body_report& report, base::text& problem );

}