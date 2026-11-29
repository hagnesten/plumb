#pragma once

#include "loader/dos/le/le.h"

namespace loader {

	struct le_fixup {

		uint32_t page = 0;
		int32_t site = 0;
		uint8_t source = 0;
		uint8_t flags = 0;
		uint16_t object = 0;
		uint32_t offset = 0;
		uint32_t additive = 0;

	};

	struct le_import {

		uint16_t module = 0;
		uint32_t value = 0;
		bool by_name = false;
		uint64_t address = 0;

	};

	struct le_target {

		uint64_t linear = 0;
		uint32_t selector = 0;
		uint32_t local = 0;
		bool far_flat = false;

	};

	struct le_fixup_counts {

		uint32_t records = 0;
		uint32_t sites = 0;
		uint32_t applied = 0;
		uint32_t internal = 0;
		uint32_t ordinals = 0;
		uint32_t names = 0;
		uint32_t entries = 0;
		uint32_t chained = 0;
		uint32_t unresolved = 0;
		uint32_t bad = 0;

	};

	enum le_source_type : uint8_t {

		LE_SOURCE_BYTE = 0,
		LE_SOURCE_SELECTOR = 2,
		LE_SOURCE_FAR16 = 3,
		LE_SOURCE_OFFSET16 = 5,
		LE_SOURCE_FAR32 = 6,
		LE_SOURCE_OFFSET32 = 7,
		LE_SOURCE_RELATIVE32 = 8,

	};

	enum le_target_type : uint8_t {

		LE_TARGET_INTERNAL = 0,
		LE_TARGET_ORDINAL = 1,
		LE_TARGET_NAME = 2,
		LE_TARGET_ENTRY = 3,

	};

	constexpr uint8_t le_source_mask = 0x0F;

	constexpr uint8_t le_source_alias = 0x10;

	constexpr uint8_t le_source_list = 0x20;

	constexpr uint8_t le_flag_additive = 0x04;

	constexpr uint8_t le_flag_chain = 0x08;

	constexpr uint8_t le_flag_target32 = 0x10;

	constexpr uint8_t le_flag_additive32 = 0x20;

	constexpr uint8_t le_flag_number16 = 0x40;

	constexpr uint8_t le_flag_ordinal8 = 0x80;

	const wchar_t* le_source_name ( uint8_t source );

	uint32_t le_read_value ( const binary& file, uint64_t at, int32_t size );

	uint64_t le_record ( const binary& file, uint64_t at, uint64_t end, uint32_t page, base::list < le_fixup >& out );

	bool le_read_fixups ( const binary& file, const le_info& info, base::list < le_fixup >& out, le_fixup_counts& counts );

	int32_t le_find_import ( const base::list < le_import >& imports, uint16_t module, uint32_t value, bool by_name );

	void le_want_import ( base::list < le_import >& imports, uint16_t module, uint32_t value, bool by_name );

	void le_collect_imports ( const base::list < le_fixup >& fixups, const base::list < le_entry_point >& entries, base::list < le_import >& imports );

	void le_imports ( binary& file, const le_info& info, const base::list < base::text >& modules, base::list < le_import >& imports, uint64_t area );

	int32_t le_page_object ( const base::list < le_object >& objects, uint32_t page );

	void le_object_target ( const le_object& owner, uint32_t offset, bool alias, le_target& out );

	bool le_resolve ( const le_fixup& item, const base::list < le_object >& objects, const base::list < le_entry_point >& entries, const base::list < le_import >& imports, le_target& out );

	void le_store ( binary& file, uint64_t at, uint64_t limit, int32_t size, uint32_t value );

	bool le_patch ( binary& file, const le_object& owner, uint64_t at, uint8_t source, const le_target& target, uint32_t additive, bool add );

	void le_chain ( binary& file, const le_object& owner, uint64_t page_at, uint32_t first, const le_object& target, le_fixup_counts& counts );

	void le_apply ( binary& file, const le_info& info, const base::list < le_object >& objects, const base::list < le_entry_point >& entries, const base::list < le_import >& imports, const base::list < le_fixup >& fixups, le_fixup_counts& counts );

}
