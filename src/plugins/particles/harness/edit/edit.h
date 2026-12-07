#pragma once

#include "plugins/particles/core/core.h"
#include "plugins/shared/local_archive/local_archive.h"

namespace harness {

	constexpr int32_t edit_line_room = 1024;

	bool edit_mode ( particles::editor& editor, plugin::host& owner );

	bool edit_all_mode ( particles::editor& editor, plugin::host& owner );

	bool edit_check ( particles::editor& editor, const wchar_t* rest, base::writer& result );

}