#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct uboot_header {

		uint32_t size = 0;
		uint32_t load = 0;
		uint32_t entry = 0;
		uint32_t stamp = 0;
		uint8_t os = 0;
		uint8_t arch = 0;
		uint8_t kind = 0;
		uint8_t compression = 0;
		wchar_t name [ 33 ] = { };

	};

	bool uboot_read ( const uint8_t* data, uint64_t size, uboot_header& out );

	machine uboot_machine ( uint8_t arch, bool& big, bool& wide );

	const wchar_t* uboot_kind ( uint8_t kind );

	const wchar_t* uboot_compression ( uint8_t compression );

	bool uboot_parse ( binary& file );

}