#pragma once

#include "plugins/api/api.h"
#include "assets/model/model.h"

namespace harness {

	bool assets_mode ( plugin::host& owner );

	void map_archive_parts ( const wchar_t* path, assets::asset_archive& archive );

}