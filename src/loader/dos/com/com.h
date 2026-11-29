#pragma once

#include "loader/binary/binary.h"

namespace loader {

	constexpr uint32_t com_load_segment = 0x1000;

	constexpr uint64_t com_limit = 0xFF00;

	bool com_parse ( binary& file );

}
