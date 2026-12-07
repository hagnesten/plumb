#pragma once

#include "base/types/types.h"
#include "assets/model/model.h"

namespace host {

	bool assets_test_mode ( );

	void map_archive_parts ( const wchar_t* path, assets::asset_archive& archive );

}