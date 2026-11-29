#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct le_info {

		uint64_t at = 0;
		bool lx = false;
		uint8_t byte_order = 0;
		uint8_t word_order = 0;
		uint32_t level = 0;
		uint16_t cpu = 0;
		uint16_t system = 0;
		uint32_t version = 0;
		uint32_t flags = 0;
		uint32_t pages = 0;
		uint32_t eip_object = 0;
		uint32_t eip = 0;
		uint32_t esp_object = 0;
		uint32_t esp = 0;
		uint32_t page_size = 0;
		uint32_t page_shift = 0;
		uint32_t fixup_size = 0;
		uint32_t fixup_checksum = 0;
		uint32_t loader_size = 0;
		uint32_t loader_checksum = 0;
		uint32_t object_table = 0;
		uint32_t object_count = 0;
		uint32_t page_table = 0;
		uint32_t iter_pages = 0;
		uint32_t resource_table = 0;
		uint32_t resource_count = 0;
		uint32_t resident_table = 0;
		uint32_t entry_table = 0;
		uint32_t directives = 0;
		uint32_t directive_count = 0;
		uint32_t fixup_pages = 0;
		uint32_t fixup_records = 0;
		uint32_t import_modules = 0;
		uint32_t import_count = 0;
		uint32_t import_procs = 0;
		uint32_t page_checksums = 0;
		uint32_t data_pages = 0;
		uint32_t preload = 0;
		uint32_t nonresident_table = 0;
		uint32_t nonresident_size = 0;
		uint32_t nonresident_checksum = 0;
		uint32_t auto_data = 0;
		uint32_t debug_info = 0;
		uint32_t debug_length = 0;
		uint32_t instance_preload = 0;
		uint32_t instance_demand = 0;
		uint32_t heap = 0;
		uint32_t stack = 0;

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
		uint64_t span = 0;

	};

	struct le_entry_point {

		uint32_t ordinal = 0;
		uint8_t type = 0;
		uint8_t flags = 0;
		uint16_t object = 0;
		uint32_t offset = 0;
		uint16_t gate = 0;
		uint16_t module = 0;
		uint32_t value = 0;
		base::text name;
		bool named = false;

	};

	struct le_page_counts {

		uint32_t legal = 0;
		uint32_t iterated = 0;
		uint32_t compressed = 0;
		uint32_t zero = 0;
		uint32_t invalid = 0;
		uint32_t range = 0;
		uint32_t failed = 0;

	};

	enum le_page_type : uint8_t {

		LE_PAGE_LEGAL = 0,
		LE_PAGE_ITERATED = 1,
		LE_PAGE_INVALID = 2,
		LE_PAGE_ZERO = 3,
		LE_PAGE_RANGE = 4,
		LE_PAGE_COMPRESSED = 5,

	};

	constexpr uint32_t le_object_readable = 0x0001;

	constexpr uint32_t le_object_writable = 0x0002;

	constexpr uint32_t le_object_executable = 0x0004;

	constexpr uint32_t le_object_big = 0x2000;

	constexpr uint32_t le_section_object = 0x80000000u;

	const wchar_t* le_cpu_name ( uint16_t cpu );

	const wchar_t* le_page_name ( uint8_t type );

	const wchar_t* le_entry_name ( uint8_t type );

	bool le_read ( const binary& file, le_info& out );

	bool le_page ( const binary& file, const le_info& info, uint32_t page, uint64_t& offset, uint64_t& length, uint8_t& type );

	bool le_load_page ( const binary& file, const le_info& info, uint32_t page, uint8_t* out, uint32_t room, le_page_counts& counts );

	void le_read_objects ( const binary& file, const le_info& info, base::list < le_object >& objects );

	void le_load_objects ( binary& file, const le_info& info, base::list < le_object >& objects, le_page_counts& counts );

	void le_read_entries ( const binary& file, const le_info& info, base::list < le_entry_point >& out );

	le_entry_point* le_find_entry ( base::list < le_entry_point >& entries, uint32_t ordinal );

	const le_entry_point* le_find_entry ( const base::list < le_entry_point >& entries, uint32_t ordinal );

	void le_read_names ( const binary& file, uint64_t at, uint64_t end, base::list < le_entry_point >& entries, base::text& first );

	void le_read_modules ( const binary& file, const le_info& info, base::list < base::text >& out );

	bool le_import_name ( const binary& file, const le_info& info, uint32_t offset, base::text& out );

	void le_exports ( binary& file, const le_info& info, const base::list < le_entry_point >& entries, const base::list < le_object >& objects, const base::list < base::text >& modules );

	bool le_sixteen ( const le_object& item );

	bool le_parse ( binary& file );

}
