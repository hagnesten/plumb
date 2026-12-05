#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace debugger {

	struct unwind_reader {

		void* context = nullptr;
		bool ( *read ) ( void* context, uint64_t address, void* out, size_t size ) = nullptr;

	};

	struct unwind_module {

		uint64_t base = 0;
		uint64_t size = 0;
		bool loaded = false;
		bool usable = false;
		base::list < uint8_t > table;

	};

	struct stack_frame {

		uint64_t pc = 0;
		uint64_t sp = 0;
		bool from_tables = false;

	};

	constexpr int32_t unwind_registers = 16;

	bool read_u64 ( const unwind_reader& reader, uint64_t address, uint64_t& value );

	bool load_unwind_table ( const unwind_reader& reader, unwind_module& module );

	bool find_function ( const unwind_module& module, uint32_t rva, uint32_t& begin, uint32_t& end, uint32_t& info );

	int32_t unwind_slots ( uint8_t op, uint8_t info );

	bool unwind_step ( const unwind_reader& reader, base::list < unwind_module >& modules, uint64_t* registers, uint64_t& pc, bool& from_tables );

	int32_t walk_stack ( const unwind_reader& reader, base::list < unwind_module >& modules, uint64_t pc, const uint64_t* registers, stack_frame* out, int32_t room );

	int32_t walk_frames32 ( const unwind_reader& reader, uint64_t pc, uint64_t sp, uint64_t frame, stack_frame* out, int32_t room );

}
