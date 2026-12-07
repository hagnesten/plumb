#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t import_index_rate = 8;

	constexpr int32_t import_fork_depth = 6;

	constexpr uint8_t import_loads = 1;

	constexpr uint8_t import_missing = 2;

	void game_path_of ( const wchar_t* entry_path, base::writer& out );

	const wchar_t* path_leaf ( const wchar_t* path );

}