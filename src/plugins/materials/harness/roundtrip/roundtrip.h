#pragma once

#include "plugins/api/api.h"

namespace harness {

	bool same_material ( const uint8_t* before, uint64_t before_size, const uint8_t* after, uint64_t after_size );

	bool material_roundtrip_mode ( plugin::host& owner );

}