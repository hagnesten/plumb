#pragma once

#include "plugins/api/api.h"
#include "base/list/list.h"

namespace harness {

	constexpr int32_t import_rings = 6;

	constexpr int32_t import_segments = 10;

	constexpr float import_radius = 10.0f;

	void sphere_obj ( base::list < char >& out );

	void sphere_smd ( const wchar_t* root, const wchar_t* child, base::list < char >& out );

	bool model_import_all_mode ( plugin::host& owner );

}