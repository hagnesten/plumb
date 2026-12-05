#pragma once

#include "decompiler/lift/machine/machine.h"
#include "decompiler/lift/mips/effects/mips_effects.h"
#include "mips/instruction/instruction.h"

namespace decompiler {

	struct mips_place {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	bool mips_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	struct mips_machine : machine {

		bool wide = false;
		bool wide_abi = false;
		bool big = true;
		uint64_t pointer = 0;
		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		bool call_void = false;
		bool call_float = false;
		int32_t hi = -1;
		int32_t lo = -1;
		int32_t fp_condition = -1;
		base::list < int64_t > constant_slots;
		base::list < int64_t > constant_values;

		void start_block ( );

		uint8_t width ( ) const;

		int32_t gpr ( uint32_t reg );

		void set_gpr ( uint32_t reg, int32_t value );

		int32_t fpr ( uint32_t reg, uint8_t size );

		void set_fpr ( uint32_t reg, int32_t value );

		bool stack_of ( uint32_t reg, int64_t& offset );

		mips_place place ( uint32_t base, int64_t displacement );

		int32_t place_address ( const mips_place& where );

		int32_t fetch ( const mips_place& where, uint8_t size, uint8_t bits );

		void deposit ( const mips_place& where, uint8_t size, int32_t value, uint64_t at );

		int32_t branch_test ( const mips::instruction& ins );

		int32_t call ( const mips::instruction& ins, uint64_t target_address );

		void finish_call ( const mips::instruction& ins, int32_t made );

		void forget_calls ( );

		void opaque ( const mips::instruction& ins, uint64_t def );

		bool special_op ( const mips::instruction& ins );

		bool immediate_op ( const mips::instruction& ins );

		bool memory_op ( const mips::instruction& ins );

		bool float_op ( const mips::instruction& ins );

		void system_call ( const mips::instruction& ins, uint64_t live_after, uint64_t def );

		void step ( const mips::instruction& ins, uint64_t live_after, uint64_t def );

	};

}