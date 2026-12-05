#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct efi_section {

		wchar_t name [ 9 ] = { };
		uint32_t address = 0;
		uint32_t size = 0;
		uint64_t offset = 0;
		uint32_t raw = 0;
		uint32_t flags = 0;

	};

	struct efi_image {

		base::text name;
		uint64_t offset = 0;
		uint64_t length = 0;
		bool te = false;
		uint16_t machine_code = 0;
		uint16_t subsystem = 0;
		uint64_t base = 0;
		uint32_t entry = 0;
		uint32_t span = 0;
		base::list < efi_section > sections;

	};

	machine efi_machine ( uint16_t code );

	const wchar_t* efi_subsystem ( uint16_t subsystem );

	bool efi_image_read ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t length, bool te, efi_image& out );

	uint64_t efi_map_image ( binary& file, const efi_image& image, uint64_t address );

}