#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct macho_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t origin = 0;
		bool big = false;
		bool wide = false;

		uint8_t u8 ( uint64_t at ) const;
		uint16_t u16 ( uint64_t at ) const;
		uint32_t u32 ( uint64_t at ) const;
		uint64_t u64 ( uint64_t at ) const;
		uint64_t word ( uint64_t at ) const;
		uint64_t uleb ( uint64_t& at, uint64_t end ) const;
		int64_t sleb ( uint64_t& at, uint64_t end ) const;
		int32_t cstring ( uint64_t at, uint64_t end, wchar_t* out, int32_t room ) const;

	};

	struct macho_segment {

		wchar_t name [ 17 ] = { };
		uint64_t address = 0;
		uint64_t memory = 0;
		uint64_t offset = 0;
		uint64_t file = 0;
		uint32_t initial = 0;
		uint32_t flags = 0;

	};

	struct macho_section {

		wchar_t segment [ 17 ] = { };
		wchar_t name [ 17 ] = { };
		uint64_t address = 0;
		uint64_t size = 0;
		uint32_t offset = 0;
		uint32_t flags = 0;
		uint32_t first = 0;
		uint32_t stride = 0;
		int32_t index = -1;

	};

	struct macho_symbol {

		uint32_t name = 0;
		uint8_t type = 0;
		uint8_t section = 0;
		uint16_t desc = 0;
		uint64_t value = 0;

	};

	struct macho_bind {

		base::text name;
		int32_t ordinal = 0;
		uint64_t slot = 0;
		int32_t order = 0;
		bool weak = false;

	};

	struct macho_candidate {

		symbol item;
		int32_t rank = 0;
		int32_t order = 0;

	};

	bool macho_parse ( binary& file );

	bool macho_strip ( wchar_t* text );

	void macho_walk_trie ( const macho_reader& r, uint64_t start, uint64_t end, uint64_t node, wchar_t* prefix, int32_t length, int32_t depth, int32_t& budget, uint64_t text, base::list < exported >& out, bool& stripped );

	const wchar_t* macho_cpu_name ( uint32_t cpu, uint32_t subtype );

	machine macho_machine ( uint32_t cpu );

	const wchar_t* macho_file_type ( uint32_t type );

}
