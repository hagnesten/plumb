#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct le_info {

		uint64_t at = 0;
		bool lx = false;
		uint16_t cpu = 0;
		uint16_t system = 0;
		uint32_t flags = 0;
		uint32_t pages = 0;
		uint32_t eip_object = 0;
		uint32_t eip = 0;
		uint32_t esp_object = 0;
		uint32_t esp = 0;
		uint32_t page_size = 0;
		uint32_t page_shift = 0;
		uint32_t object_table = 0;
		uint32_t object_count = 0;
		uint32_t page_table = 0;
		uint32_t resident_table = 0;
		uint32_t entry_table = 0;
		uint32_t import_modules = 0;
		uint32_t import_count = 0;
		uint32_t data_pages = 0;
		uint32_t nonresident_table = 0;
		uint32_t nonresident_size = 0;

	};

	struct le_object {

		uint32_t size = 0;
		uint32_t base = 0;
		uint32_t flags = 0;
		uint32_t first_page = 0;
		uint32_t page_count = 0;
		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t raw = 0;

	};

	const wchar_t* le_cpu_name ( uint16_t cpu );

	bool le_read ( const binary& file, le_info& out );

	bool le_page ( const binary& file, const le_info& info, uint32_t page, uint64_t& offset, uint64_t& length );

	void le_load_objects ( binary& file, const le_info& info, base::list < le_object >& objects );

	void le_read_names ( binary& file, const le_info& info, uint64_t at, uint64_t end, const base::list < le_object >& objects, base::text& first );

	bool le_entry ( const binary& file, const le_info& info, uint32_t ordinal, uint32_t& object, uint32_t& offset );

	bool le_parse ( binary& file );

}
