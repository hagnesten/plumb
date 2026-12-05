#pragma once

#include "decompiler/lift/machine/machine.h"
#include "decompiler/lift/arm32/effects/arm32_effects.h"
#include "arm32/instruction/instruction.h"

namespace decompiler {

	struct a32_place {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	bool a32_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	struct arm32_machine : machine {

		bool hard_float = true;
		bool big = false;
		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		bool call_void = false;
		bool call_float = false;
		int32_t frame_reg = -1;
		bool guarded = false;
		int32_t chain_code = -1;
		int32_t high_vars [ 16 ];
		int32_t outer_kind = 0;
		int32_t outer_a = -1;
		int32_t outer_b = -1;
		uint8_t outer_size = 4;

		void start_block ( );

		int32_t gpr ( uint32_t reg );

		void set_gpr ( uint32_t reg, int32_t value );

		int32_t fp_read ( const arm32::operand& item );

		void fp_write ( const arm32::operand& item, int32_t value );

		int32_t high_var ( uint32_t reg );

		void vector_block ( const arm32::instruction& ins, a32 kind );

		int32_t shifted ( const arm32::operand& item, int32_t value );

		int32_t source ( const arm32::instruction& ins, int32_t index );

		bool stack_of ( uint32_t reg, int64_t& offset );

		a32_place place ( const arm32::instruction& ins, const arm32::operand& m );

		int32_t place_address ( const a32_place& where );

		int32_t fetch ( const a32_place& where, uint8_t size, uint8_t bits );

		void deposit ( const a32_place& where, uint8_t size, int32_t value, uint64_t at );

		void writeback ( const arm32::instruction& ins, const arm32::operand& m );

		int32_t test ( int32_t cond );

		int32_t float_test ( int32_t cond );

		void assign ( const arm32::instruction& ins, uint32_t reg, int32_t value );

		int32_t call ( const arm32::instruction& ins, uint64_t target_address );

		void finish_call ( const arm32::instruction& ins, int32_t made );

		void forget_calls ( );

		void opaque ( const arm32::instruction& ins, uint64_t def );

		void memory_op ( const arm32::instruction& ins, a32 kind );

		void block_op ( const arm32::instruction& ins, a32 kind );

		bool float_op ( const arm32::instruction& ins, a32 kind );

		bool integer_op ( const arm32::instruction& ins, a32 kind );

		void step ( const arm32::instruction& ins, a32 kind, uint64_t live_after, uint64_t def );

	};

}