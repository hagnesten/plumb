#pragma once

#include "ui/core/app/app.h"

namespace ui {

	constexpr int32_t particle_entry_limit = 48;

	constexpr float particle_speed_rate = 1.5f;

	constexpr int32_t particle_puff_slot = render::particle_texture_slots - 1;

	constexpr int32_t particle_puff_size = 128;

	constexpr float particle_puff_brightness = 1.25f;

}