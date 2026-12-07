#pragma once

#include "plugins/particles/core/core.h"
#include "plugins/shared/disk/disk.h"

namespace particles {

	constexpr int32_t editor_change_limit = 200;

	using disk::game_root_count;

	using disk::game_roots;

	using disk::game_path_start;

	using disk::native_path;

	using disk::make_folders;

	using disk::write_bytes;

	using disk::read_bytes_from_disk;

}