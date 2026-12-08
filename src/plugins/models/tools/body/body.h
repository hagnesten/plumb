#pragma once

#include "plugins/models/core/core.h"
#include "assets/body_mesh/body_mesh.h"

namespace models {

	constexpr int32_t body_spec_limit = 1 << 20;

	bool read_body_spec ( const wchar_t* spec, base::list < wchar_t >& out );

	bool model_triangles_face_normals ( const assets::model_mesh& mesh );

	void flip_import_winding ( assets::import_mesh& mesh );

	bool body_self_test ( base::writer& report );

}