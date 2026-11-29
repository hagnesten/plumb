#pragma once

#include "loader/binary/binary.h"
#include "loader/firmware/options/options.h"

namespace loader {

	int32_t raw_cortex_handlers ( binary& file );

	void raw_place_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t offset, uint64_t length, bool code );

}
