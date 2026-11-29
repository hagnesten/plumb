#pragma once

#include "loader/binary/binary.h"
#include "loader/dwarf/sections/sections.h"

namespace loader::dwarf {

	enum class patch : int32_t {

		NONE,
		ABSOLUTE,
		ADD,
		SUBTRACT,
		SET,
		SUBTRACT6,
		SET6,

	};

	struct relocation_rule {

		uint16_t machine;
		uint32_t type;
		uint32_t width;
		patch kind;

	};

	struct image_section {

		base::text name;
		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool compressed = false;

	};

	struct image_sections {

		base::list < image_section > items;
		base::list < base::list < uint8_t > > owned;
		bool big = false;
		int32_t address_size = 8;
		bool relocatable = false;
		uint64_t lowest = 0;

	};

	struct elf_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool big = false;
		bool wide = false;
		uint16_t type = 0;
		uint16_t machine = 0;

	};

	struct elf_header_entry {

		uint32_t name = 0;
		uint32_t type = 0;
		uint64_t flags = 0;
		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t link = 0;
		uint32_t info = 0;
		uint64_t alignment = 0;
		uint64_t entry_size = 0;

	};

	extern const relocation_rule relocation_rules [ 29 ];

	patch relocation_kind ( uint16_t machine, uint32_t type, uint32_t& width );

	uint64_t image_load_value ( const uint8_t* at, uint32_t width, bool big );

	void image_store_value ( uint8_t* at, uint32_t width, bool big, uint64_t value );

	void image_copy_name ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t limit, base::text& out );

	bool gather_elf ( const uint8_t* data, uint64_t size, image_sections& out );

	bool gather_macho ( const loader::binary& file, image_sections& out );

	bool gather_pe ( const uint8_t* data, uint64_t size, image_sections& out );

	bool gather_image ( const loader::binary& file, image_sections& out );

	void relocate_elf ( const elf_view& view, const base::list < elf_header_entry >& headers, uint32_t target, base::list < uint8_t >& bytes );

}
