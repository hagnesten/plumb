#pragma once

#include "loader/binary/binary.h"

namespace loader {

	constexpr uint32_t esp_segment_limit = 16;

	bool esp_address ( uint32_t address );

	bool esp_code ( uint32_t address );

	bool esp_walk ( const uint8_t* data, uint64_t size, uint64_t start, uint32_t count );

	bool esp_risc ( uint32_t chip );

	bool esp_parse ( binary& file );

}
