#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr double autosave_delay = 60.0;

	constexpr int32_t autosave_path_room = 1024;

	constexpr int32_t autosave_note_room = 4096;

	void autosave_note_path ( const wchar_t* path, base::writer& out );

}