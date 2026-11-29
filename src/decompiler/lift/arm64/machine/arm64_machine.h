#pragma once

#include "decompiler/lift/machine/machine.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	struct a64_place {

		bool stack = false;
		bool absolute = false;
		int64_t slot = 0;
		uint64_t target = 0;
		int32_t address = -1;

	};

	extern const int32_t a64_x86_codes [ 14 ];

	bool a64_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room );

	int64_t a64_expand_float ( int64_t imm8, uint8_t width );

	int32_t a64_bare ( const builder& k, int32_t e );

	bool a64_shifted_product ( const builder& k, int32_t e, int32_t& subject, int64_t& magic, int64_t& amount, uint8_t& bits );

	bool a64_unsigned_quotient ( uint64_t magic, int32_t shift, uint64_t divisor, bool added );

	bool a64_signed_quotient ( int64_t magic, int32_t shift, int64_t divisor );

	arm64::operand a64_general_operand ( uint8_t reg, bool wide );

	struct arm64_machine : machine {

		uint64_t wide_live = 0;
		uint64_t call_mask = 0;
		int32_t call_integers = -1;
		int32_t call_floats = -1;
		bool call_void = false;
		bool call_float = false;
		uint8_t flag_nzcv = 0;
		bool frame_free = false;
		uint64_t cookie_global = 0;
		uint64_t cookie_check = 0;
		bool fail_dies = false;
		base::list < int32_t > guard_vars;
		base::list < int32_t > guard_stmts;
		base::list < int32_t > guard_values;

		int32_t reg_read ( const arm64::operand& item, uint8_t width );

		int32_t modified ( const arm64::operand& item, int32_t value, uint8_t width );

		int32_t source ( const arm64::instruction& ins, int32_t index, uint8_t width );

		int32_t fp_source ( const arm64::instruction& ins, int32_t index, uint8_t width );

		void put ( const arm64::operand& item, int32_t value );

		bool stack_of ( uint8_t reg, int64_t& offset );

		a64_place place ( const arm64::instruction& ins, const arm64::operand& m, int64_t extra );

		int32_t fetch ( const a64_place& where, uint8_t size, uint8_t bits );

		int32_t stored ( const arm64::operand& item, uint8_t size );

		void deposit ( const arm64::instruction& ins, const arm64::operand& m, int64_t extra, uint8_t size, const arm64::operand& from );

		int32_t product_read ( const arm64::instruction& ins, int32_t index, uint8_t width );

		int32_t halved ( int32_t value );

		int32_t added_quotient ( int32_t value, int64_t amount );

		bool vector_op ( const arm64::instruction& ins );

		int32_t place_address ( const a64_place& where );

		int32_t lane_shape ( const arm64::operand& list );

		int32_t lane_pack ( const arm64::operand& list, int32_t count, int32_t shape );

		void lane_members ( const arm64::operand& list, int32_t count, int32_t shape, int32_t made, uint64_t at );

		bool structure_op ( const arm64::instruction& ins );

		bool atomic_op ( const arm64::instruction& ins );

		void writeback ( const arm64::operand& m );

		bool guard_slot ( uint64_t address ) const;

		int32_t cookie_test ( int32_t cond );

		bool guard_call ( int32_t made, uint64_t direct );

		bool tls_value ( int32_t e ) const;

		int32_t test ( int32_t cond );

		int32_t float_test ( int32_t cond );

		bool nzcv_holds ( uint8_t nzcv, int32_t cond ) const;

		int32_t compare_value ( int32_t value, uint8_t size );

		int32_t call ( const arm64::instruction& ins, uint64_t target_address );

		void finish_call ( const arm64::instruction& ins, int32_t made );

		void forget_calls ( );

		void opaque ( const arm64::instruction& ins, uint64_t def );

		void memory_op ( const arm64::instruction& ins, const a64_access& access );

		void select ( const arm64::instruction& ins, a64 kind );

		void choose ( const arm64::operand& target, int32_t condition_value, int32_t yes, int32_t no, int32_t kept, uint8_t bits, uint64_t at );

		void conditional_compare ( const arm64::instruction& ins, a64 kind );

		void bitfield ( const arm64::instruction& ins, a64 kind );

		void floating ( const arm64::instruction& ins, a64 kind );

		void step ( const arm64::instruction& ins, a64 kind, uint64_t live_after, uint64_t def );

	};

}
