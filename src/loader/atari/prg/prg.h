#pragma once

#include "loader/binary/binary.h"

namespace loader {

	constexpr uint64_t prg_base = 0x10000;

	constexpr uint64_t prg_header = 28;

	bool prg_parse ( binary& file );

}
