#pragma once

#include "plugins/models/core/core.h"
#include "assets/hull_write/hull_write.h"

namespace models {

	int32_t first_hull_node ( const assets::kv3_tree& tree, int32_t part, int32_t index );

	int32_t rebuild_part_hulls ( assets::kv3_tree& tree, int32_t part, int32_t& skipped );

}