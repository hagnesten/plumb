#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t preset_count = 6;

	constexpr int32_t shortcut_count = 14;

	extern const wchar_t* const preset_names [ preset_count ];

	extern const wchar_t* const preset_notes [ preset_count ];

	extern const wchar_t* const shortcut_keys [ shortcut_count ];

	extern const wchar_t* const shortcut_actions [ shortcut_count ];

}