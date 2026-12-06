#pragma once

#include "decompiler/lift/machine/machine.h"
#include "decompiler/lift/described/operands/described_operands.h"

namespace decompiler {

	struct dplace {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	struct described_machine : machine {

		const dcpu* cpu = nullptr;
		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		int32_t test_left = -1;
		int32_t test_right = -1;
		uint8_t test_size = 0;
		int32_t test_expr = -1;
		int32_t test_result = -1;
		int8_t test_sign = -1;
		int32_t test_reg = -1;
		int32_t test_source = -1;
		int32_t test_made = -1;

		void retreat_pres ( const dins& ins );

		void advance_posts ( const dins& ins );

		bool memory_target ( const dins& ins );

		bool compare ( const dins& ins );

		bool stack_move ( const dins& ins );

		void start_block ( );

		uint8_t width ( ) const;

		uint64_t mask ( ) const;

		int32_t gpr ( int32_t reg );

		void set_gpr ( int32_t reg, int32_t value );

		bool stack_of ( int32_t reg, int64_t& offset );

		dplace place ( int32_t base, int64_t displacement );

		dplace place_of ( const doperand& item );

		int32_t place_address ( const dplace& where );

		int32_t fetch ( const dplace& where, uint8_t size, uint8_t bits );

		void deposit ( const dplace& where, uint8_t size, int32_t value, uint64_t at );

		int32_t value_of ( const doperand& item, uint8_t size );

		int32_t narrowed ( int32_t value, uint8_t size );

		int32_t branch_test ( const dins& ins );

		int32_t call ( const dins& ins );

		void forget_calls ( const dins& ins );

		void opaque ( const dins& ins, uint64_t def );

		bool arithmetic ( const dins& ins );

		bool atomic ( const dins& ins );

		void step ( const dins& ins, uint64_t live_after, uint64_t def );

	};

}