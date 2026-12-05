#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct kallsyms_symbol {

		base::text name;
		uint64_t address = 0;
		wchar_t kind = 0;

	};

	struct kallsyms_layout {

		uint64_t count_at = 0;
		uint64_t names = 0;
		uint64_t markers = 0;
		uint64_t token_table = 0;
		uint64_t token_index = 0;
		uint64_t offsets = 0;
		uint64_t relative_base = 0;
		uint32_t count = 0;
		uint32_t marker_count = 0;
		int32_t marker_size = 4;
		bool absolute = false;
		uint64_t token_offset [ 256 ] = { };

	};

	struct kallsyms_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool big = false;
		bool wide = true;

		uint16_t u16 ( uint64_t at ) const;

		uint32_t u32 ( uint64_t at ) const;

		uint64_t u64 ( uint64_t at ) const;

		uint64_t word ( uint64_t at ) const;

	};

	bool kallsyms_tokens ( const kallsyms_reader& r, uint64_t digits, kallsyms_layout& out );

	bool kallsyms_markers ( const kallsyms_reader& r, kallsyms_layout& out );

	uint64_t kallsyms_walk ( const kallsyms_reader& r, uint64_t at, uint32_t entries );

	bool kallsyms_count ( const kallsyms_reader& r, kallsyms_layout& out );

	bool kernel_address ( const kallsyms_reader& r, uint64_t value );

	bool kallsyms_addresses ( const kallsyms_reader& r, kallsyms_layout& out );

	bool kallsyms_find ( const kallsyms_reader& r, kallsyms_layout& out );

	bool kallsyms_read ( const kallsyms_reader& r, base::list < kallsyms_symbol >& out, kallsyms_layout& layout );

	int32_t kallsyms_apply ( binary& file, bool big );

}