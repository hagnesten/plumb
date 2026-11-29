#pragma once

#include "loader/binary/binary.h"

namespace loader::jvm {

	constexpr uint64_t image_base = 0x10000;

	bool parse ( binary& file );

	void add_strings ( binary& file );

	void release ( binary& file );

}
