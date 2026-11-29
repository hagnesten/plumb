#pragma once

#include "loader/binary/binary.h"

namespace loader {

	constexpr uint32_t hunk_header = 0x3F3;

	constexpr uint32_t hunk_code = 0x3E9;

	constexpr uint32_t hunk_data = 0x3EA;

	constexpr uint32_t hunk_bss = 0x3EB;

	constexpr uint32_t hunk_reloc32 = 0x3EC;

	constexpr uint32_t hunk_symbol = 0x3F0;

	constexpr uint32_t hunk_debug = 0x3F1;

	constexpr uint32_t hunk_end = 0x3F2;

	constexpr uint32_t hunk_drel32 = 0x3F7;

	constexpr uint32_t hunk_reloc32short = 0x3FC;

	constexpr uint32_t hunk_relreloc32 = 0x3FD;

	constexpr uint32_t hunk_limit = 256;

	constexpr uint64_t hunk_base = 0x10000;

	struct hunk_layout {

		uint64_t address [ hunk_limit ] = { };
		uint64_t length [ hunk_limit ] = { };
		uint64_t image [ hunk_limit ] = { };
		uint32_t type [ hunk_limit ] = { };
		uint32_t count = 0;
		uint32_t first = 0;

	};

	bool hunk_sizes ( const uint8_t* data, uint64_t size, uint64_t& at, hunk_layout& layout );

	bool hunk_relocate ( base::list < uint8_t >& image, const hunk_layout& layout, uint32_t target, uint32_t from, uint64_t offset );

	bool hunk_parse ( binary& file );

}
