#pragma once

#include "loader/binary/binary.h"

namespace loader {

	bool firmware_parse ( binary& file );

	bool firmware_format ( format type );

	uint32_t image_big32 ( const uint8_t* data, uint64_t size, uint64_t at );

	uint32_t image_big16 ( const uint8_t* data, uint64_t size, uint64_t at );

	uint32_t image_little32 ( const uint8_t* data, uint64_t size, uint64_t at );

	void image_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t offset, uint64_t size, uint64_t raw, kind type );

	void image_symbol ( binary& file, const wchar_t* name, uint64_t address, bool entry );

	void image_reset ( binary& file, format type, machine arch );

}
