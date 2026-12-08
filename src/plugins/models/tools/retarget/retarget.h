#pragma once

#include "plugins/models/core/core.h"
#include "assets/retarget/retarget.h"

namespace models {

	void retarget_game_path ( const wchar_t* template_path, const wchar_t* source_path, base::writer& out );

}