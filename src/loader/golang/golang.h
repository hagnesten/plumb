#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct go_table {

		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t magic = 0;
		uint8_t pointer = 8;
		uint8_t quantum = 1;

	};

	struct go_reader_view {

		const binary* file;
		uint64_t start;
		uint64_t limit;
		uint8_t pointer;

	};

	constexpr uint32_t go_12 = 0xFFFFFFFBu;
	constexpr uint32_t go_116 = 0xFFFFFFFAu;
	constexpr uint32_t go_118 = 0xFFFFFFF0u;
	constexpr uint32_t go_120 = 0xFFFFFFF1u;

	bool go_known_magic ( uint32_t value );

	bool go_plausible ( const binary& file, uint64_t offset );

	uint64_t go_word ( const go_reader_view& view, uint64_t at );

	uint32_t go_u32 ( const go_reader_view& view, uint64_t at );

	bool go_name_at ( const go_reader_view& view, uint64_t at, wchar_t* out, int32_t room );

	bool find_go_table ( const binary& file, go_table& out );

	int32_t read_go_symbols ( binary& file );

}
