#pragma once

#include "analysis/discovery/discovery.h"

namespace analysis {

	struct real_index_trace {

		uint8_t reg = 0;
		int32_t shift = 0;
		uint32_t bound = 0;
		bool bounded = false;

	};

	bool real_writes ( const x86::instruction& ins, uint8_t reg );

	bool real_bound ( const x86::instruction* ring, int32_t compare_at, int32_t before, uint64_t taken, uint32_t& bound );

	void real_trace_index ( const x86::instruction* ring, int32_t before, uint8_t reg, uint64_t taken, real_index_trace& out );

	uint32_t real_entries ( uint32_t bound, int32_t shift, uint8_t entry_size );

	bool real_table_valid ( const database& db, uint64_t target );

	bool real_table ( worker& w, const x86::instruction& jump, const real_regs& regs, uint64_t cs_base );

}
