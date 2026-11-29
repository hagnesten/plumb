#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct ne_info {

		uint64_t at = 0;
		uint8_t linker = 0;
		uint8_t revision = 0;
		uint16_t entry_table = 0;
		uint16_t entry_length = 0;
		uint16_t flags = 0;
		uint16_t auto_data = 0;
		uint16_t heap = 0;
		uint16_t stack = 0;
		uint16_t ip = 0;
		uint16_t cs = 0;
		uint16_t sp = 0;
		uint16_t ss = 0;
		uint16_t segment_count = 0;
		uint16_t module_count = 0;
		uint16_t nonresident_size = 0;
		uint16_t segment_table = 0;
		uint16_t resource_table = 0;
		uint16_t resident_table = 0;
		uint16_t module_table = 0;
		uint16_t import_table = 0;
		uint32_t nonresident_table = 0;
		uint16_t movable = 0;
		uint16_t shift = 0;
		uint8_t target = 0;
		uint16_t windows = 0;

	};

	struct ne_segment {

		uint64_t offset = 0;
		uint32_t length = 0;
		uint16_t flags = 0;
		uint32_t alloc = 0;
		uint32_t paragraph = 0;

	};

	struct ne_entry {

		uint16_t ordinal = 0;
		uint8_t segment = 0;
		uint16_t offset = 0;
		uint8_t flags = 0;
		bool named = false;
		bool moveable = false;
		bool constant = false;
		bool thunk = false;
		base::text name;

	};

	struct ne_import {

		uint16_t module = 0;
		uint16_t value = 0;
		bool by_name = false;
		uint64_t address = 0;

	};

	struct ne_counts {

		int32_t applied = 0;
		int32_t internal = 0;
		int32_t imported = 0;
		int32_t additive = 0;
		int32_t os_total = 0;
		int32_t os [ 7 ] = { };

	};

	constexpr uint32_t ne_first_paragraph = 0x1000;

	extern const wchar_t* const ne_os_fixup_names [ ];

	extern const int32_t ne_os_fixup_count;

	const wchar_t* ne_target_name ( uint8_t target );

	const wchar_t* ne_os_fixup_name ( uint16_t type );

	void ne_os_fixup ( binary& file, const ne_segment& owner, uint16_t where, uint16_t type, ne_counts& counts );

	void ne_exports ( binary& file, base::list < ne_entry >& entries, const base::list < ne_segment >& segments );

	uint64_t ne_entry_address ( const ne_entry& item, const base::list < ne_segment >& segments );

	bool ne_read ( const binary& file, ne_info& out );

	void ne_read_segments ( const binary& file, const ne_info& info, base::list < ne_segment >& out );

	void ne_read_entries ( const binary& file, const ne_info& info, base::list < ne_entry >& out );

	void ne_read_names ( binary& file, uint64_t at, uint64_t end, base::list < ne_entry >& entries, const base::list < ne_segment >& segments, base::text& first );

	int32_t ne_find_import ( const base::list < ne_import >& imports, uint16_t module, uint16_t value, bool by_name );

	void ne_patch ( binary& file, uint64_t at, uint64_t limit, uint8_t source, uint32_t selector, uint32_t offset, bool additive );

	int32_t ne_relocate ( binary& file, const base::list < ne_segment >& segments, const base::list < ne_entry >& entries, base::list < ne_import >& imports, uint32_t import_paragraph, bool apply, ne_counts& counts );

	void ne_imports ( binary& file, const ne_info& info, base::list < ne_import >& imports, uint32_t paragraph );

	void ne_notes ( binary& file, const ne_info& info, const base::text& module, const base::text& description, int32_t entries, const ne_counts& counts );

	bool ne_parse ( binary& file );

}
