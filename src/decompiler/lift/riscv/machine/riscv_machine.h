#pragma once

#include "decompiler/lift/machine/machine.h"
#include "decompiler/lift/riscv/effects/riscv_effects.h"
#include "riscv/instruction/instruction.h"

namespace decompiler {

	struct rv_place {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	bool rv_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	struct riscv_machine : machine {

		bool wide = true;
		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		bool call_void = false;
		bool call_float = false;

		void start_block ( );

		uint8_t width ( ) const;

		int32_t gpr ( uint32_t reg );

		void set_gpr ( uint32_t reg, int32_t value );

		int32_t fpr ( uint32_t reg, uint8_t size );

		void set_fpr ( uint32_t reg, int32_t value );

		bool stack_of ( uint32_t reg, int64_t& offset );

		rv_place place ( uint32_t base, int64_t displacement );

		int32_t place_address ( const rv_place& where );

		int32_t fetch ( const rv_place& where, uint8_t size, uint8_t bits );

		void deposit ( const rv_place& where, uint8_t size, int32_t value, uint64_t at );

		int32_t branch_test ( const riscv::instruction& ins );

		int32_t call ( const riscv::instruction& ins, uint64_t target_address );

		void finish_call ( const riscv::instruction& ins, int32_t made );

		void forget_calls ( );

		void opaque ( const riscv::instruction& ins, uint64_t def );

		bool integer_op ( const riscv::instruction& ins, rv kind );

		bool float_op ( const riscv::instruction& ins, rv kind );

		void system_call ( const riscv::instruction& ins, uint64_t live_after, uint64_t def );

		void step ( const riscv::instruction& ins, rv kind, uint64_t live_after, uint64_t def );

	};

}