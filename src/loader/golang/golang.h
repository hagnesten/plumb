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

	bool find_go_table ( const binary& file, go_table& out );

	int32_t read_go_symbols ( binary& file );

}
