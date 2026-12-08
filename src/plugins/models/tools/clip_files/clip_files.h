#pragma once

#include "plugins/models/core/core.h"
#include "assets/anim_import/anim_import.h"
#include "assets/gltf_anim/gltf_anim.h"
#include "assets/dmx_anim/dmx_anim.h"

namespace models {

	void import_game_path ( const wchar_t* source_path, base::writer& out );

}