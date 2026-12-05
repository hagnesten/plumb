#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "x86/instruction/instruction.h"

namespace debugger {

	struct write_slot {

		uint64_t address = 0;
		uint64_t pc = 0;

	};

	constexpr int32_t write_table_bits = 20;

	constexpr int32_t write_span_limit = 64;

	extern base::list < write_slot > write_table;

	extern uint64_t write_pending_address;

	extern int32_t write_pending_size;

	extern uint64_t write_pending_pc;

	extern int64_t write_count;

	void clear_writes ( );

	void note_write ( uint64_t address, int32_t size, uint64_t pc );

	uint64_t writer_of ( uint64_t address );

	uint64_t register_value ( const uint64_t* registers, uint8_t reg, uint64_t next );

	bool write_target ( const uint64_t* registers, const x86::instruction& ins, bool wide, uint64_t& address, int32_t& size );

	void plan_write ( const uint64_t* registers, const x86::instruction& ins, bool wide );

	void commit_write ( );

}