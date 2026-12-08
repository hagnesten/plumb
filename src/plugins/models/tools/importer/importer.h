#pragma once

#include "plugins/models/core/core.h"
#include "assets/mesh_import/mesh_import.h"
#include "assets/dmx_model/dmx_model.h"

namespace models {

	constexpr int64_t import_file_limit = 1024ll * 1024ll * 1024ll;

	bool read_import_file ( const wchar_t* path, assets::import_mesh& out, base::text& problem );

	int32_t map_import_bones ( assets::editable_doc& doc, const assets::import_mesh& mesh, base::list < int32_t >& out, int32_t& added );

	bool import_mesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const assets::import_mesh& source, bool skeleton, assets::import_result& result, int32_t& bones_added, base::text& problem );

}