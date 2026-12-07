#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t game_clip_scan_limit = 4000;

	bool read_archive_file ( services::archive_access& archive, const wchar_t* path, base::list < uint8_t >& out );

	void map_skeleton_bones ( const assets::nm_skeleton& skeleton, const assets::model_mesh& mesh, base::list < int32_t >& map );

}