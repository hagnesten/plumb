#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	struct a64_path {

		int32_t block = -1;
		uint64_t later = 0;

	};

	int32_t arm64_returned_width ( const analysis::database& db, uint64_t function, int32_t slot );

	int32_t arm64_result_registers ( const analysis::database& db, uint64_t function, bool floating, int32_t& width );

	void a64_hfa_name ( int32_t width, int32_t count, wchar_t* out, int32_t room );

	int32_t arm64_format_kinds ( const loader::binary& file, uint64_t address, uint8_t* kinds, int32_t room );

}
