#pragma once

#include "plugins/shared/stage/stage.h"
#include "assets/particles/particles.h"

namespace stage {

	bool load_effect ( const uint8_t* data, uint64_t size, const wchar_t* path, texture_source& source, assets::particle_scene& out );

	bool load_effect_path ( const wchar_t* path, texture_source& source, assets::particle_scene& out );

}