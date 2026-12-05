#pragma once

#include "decompiler/lift/machine/machine.h"
#include "ppc/instruction/instruction.h"
#include "base/list/list.h"

namespace decompiler {

	struct ppc_place {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	struct ppc_fields {

		int32_t kind [ 8 ] = { };
		int32_t a [ 8 ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		int32_t b [ 8 ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		uint8_t size [ 8 ] = { 4, 4, 4, 4, 4, 4, 4, 4 };
		uint8_t sign [ 8 ] = { };

	};

	bool ppc_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	uint64_t ppc_rotate_mask ( uint32_t first, uint32_t last );

	int32_t ppc_field_writer ( const ppc::instruction& ins, uint32_t field );

	struct ppc_machine : machine {

		bool wide = false;
		bool big = true;
		uint64_t toc = 0;
		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		bool call_void = false;
		bool call_float = false;
		ppc_fields fields;
		int32_t join_var = -1;
		uint32_t join_bit = 32;
		int32_t carry = -1;
		uint32_t link_regs = 0;
		base::list < int64_t > link_slots;
		base::list < int64_t > convert_slots;
		base::list < int32_t > convert_values;
		int32_t vector_vars [ 32 ];

		void start_block ( );

		uint8_t width ( ) const;

		int32_t gpr ( uint32_t reg, uint8_t size );

		int32_t gpr0 ( uint32_t reg, uint8_t size );

		void set_gpr ( uint32_t reg, int32_t value );

		int32_t fpr ( uint32_t reg, uint8_t size );

		void set_fpr ( uint32_t reg, int32_t value );

		int32_t vsr ( uint32_t reg );

		void set_vsr ( uint32_t reg, int32_t value, uint64_t at );

		int32_t vector_var ( uint32_t reg );

		bool stack_of ( uint32_t reg, int64_t& offset );

		ppc_place place ( uint32_t base, int64_t displacement, int32_t index );

		int32_t place_address ( const ppc_place& where );

		int32_t fetch ( const ppc_place& where, uint8_t size, uint8_t bits );

		void deposit ( const ppc_place& where, uint8_t size, int32_t value, uint64_t at );

		void set_field ( uint32_t field, int32_t kind, int32_t a, int32_t b, uint8_t size, uint8_t sign );

		void record ( int32_t value, uint8_t size );

		int32_t field_test ( uint32_t bit, bool sense );

		int32_t branch_test ( uint32_t bo, uint32_t bi );

		int32_t call ( const ppc::instruction& ins, uint64_t target_address );

		void finish_call ( const ppc::instruction& ins, int32_t made );

		void forget_calls ( );

		void opaque ( const ppc::instruction& ins, uint64_t def );

		void vector_op ( const ppc::instruction& ins, uint64_t def );

		bool memory_op ( const ppc::instruction& ins );

		bool rotate_op ( const ppc::instruction& ins );

		bool float_op ( const ppc::instruction& ins );

		bool integer_op ( const ppc::instruction& ins );

		void step ( const ppc::instruction& ins, uint64_t live_after, uint64_t def );

	};

}