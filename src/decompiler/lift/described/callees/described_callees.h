#pragma once

#include "decompiler/lift/described/operands/described_operands.h"
#include "analysis/database/database.h"

namespace decompiler {

	bool described_decode_at ( const analysis::database& db, const dcpu& cpu, uint64_t address, dins& out );

	dcpu described_frame ( const analysis::database& db, const dcpu& cpu, uint64_t function );

	uint64_t described_entry_live ( const analysis::database& db, const dcpu& cpu, uint64_t function );

	bool described_result ( const analysis::database& db, const dcpu& cpu, uint64_t function );

}