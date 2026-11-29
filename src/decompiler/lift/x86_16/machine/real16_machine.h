#pragma once

#include "decompiler/builder/builder.h"
#include "x86/instruction/instruction.h"
#include "base/list/list.h"

namespace decompiler {

	constexpr int32_t real16_slots = 18;

	constexpr int32_t real16_high_slot = 14;

	constexpr int32_t real16_high_family = 40;

	struct real16_push {

		int32_t value = -1;
		int64_t offset = 0;
		int32_t family = -1;
		bool segment = false;

	};

	struct real16_entry {

		int64_t delta = 0;
		bool known = false;
		bool bp_known = false;
		int64_t bp_delta = 0;
		int32_t flag_kind = 0;
		int32_t flag_a = -1;
		int32_t flag_b = -1;
		uint8_t flag_size = 2;
		base::list < real16_push > pushes;

	};

	enum real16_flag_kind : int32_t {

		R16F_NONE = 0,
		R16F_COMPARE = 1,
		R16F_TEST = 2,
		R16F_RESULT = 3,

	};

	struct real16_machine {

		builder* b = nullptr;
		int32_t regs [ real16_slots ];
		uint8_t widths [ real16_slots ] = { };
		bool split [ 4 ] = { };
		uint32_t assigned = 0;
		int64_t delta = 0;
		bool bp_known = false;
		int64_t bp_delta = 0;
		int32_t flag_kind = 0;
		int32_t flag_a = -1;
		int32_t flag_b = -1;
		uint8_t flag_size = 2;
		int32_t skip_pops = 0;
		int64_t ret_size = 2;
		uint64_t now = 0;
		base::list < real16_push > pushes;

		void reset ( );

		void load ( const real16_entry& entry );

		void save ( real16_entry& entry );

		int32_t var_of ( int32_t slot );

		int32_t emit ( stmt kind, int32_t left, int32_t right );

		int32_t read_slot ( int32_t slot );

		int32_t read_reg ( uint8_t reg );

		void write_reg ( uint8_t reg, int32_t value );

		void assign_now ( int32_t slot, int32_t value );

		void assign_result ( uint8_t reg, int32_t value );

		int32_t family_of ( int32_t slot ) const;

		void materialize ( int32_t slot );

		int32_t rewrite ( int32_t e, int32_t source, int32_t var, int32_t replacement, bool& stale, int32_t depth );

		int32_t spill ( int32_t value );

		void flush ( );

		void flush_loads ( );

		int32_t stack_var ( int64_t offset, uint8_t size );

		bool segment_value ( uint8_t segment, uint16_t& value );

		int32_t segment_expr ( uint8_t segment );

		int32_t far_pointer ( uint8_t segment, int32_t offset );

		int32_t pointer_to ( uint8_t segment, int32_t offset );

		int32_t offset_expr ( const x86::operand& m );

		bool stack_slot ( const x86::instruction& ins, const x86::operand& m, int64_t& slot );

		int32_t address_of ( const x86::instruction& ins, const x86::operand& m );

		int32_t read_memory ( const x86::instruction& ins, const x86::operand& m, uint8_t size );

		void write_memory ( const x86::instruction& ins, const x86::operand& m, uint8_t size, int32_t value );

		int32_t read ( const x86::instruction& ins, int32_t index );

		void write ( const x86::instruction& ins, int32_t index, int32_t value );

		int32_t intrinsic ( int32_t id, uint8_t size, int32_t a = -1, int32_t c = -1, int32_t d = -1, int32_t e = -1 );

		void set_flags ( int32_t kind, int32_t a, int32_t c, uint8_t size );

		int32_t condition ( int32_t code );

		void push ( int32_t value, int32_t family, bool segment );

		int32_t pop ( int32_t family );

		int32_t stack_value ( int64_t offset );

		void drop_below ( int64_t offset );

		int32_t call ( const x86::instruction& ins, uint64_t target, int32_t callee, int32_t count, bool pascal );

		void interrupt ( uint8_t vector, int32_t function, bool result_used );

		void string_op ( const x86::instruction& ins );

		void unhandled ( const x86::instruction& ins );

		void step ( const x86::instruction& ins, bool result_used, int32_t arg_count, bool callee_pascal );

	};

	bool real16_is_segment ( uint8_t reg );

	int32_t real16_slot ( uint8_t reg );

	void real16_known ( const builder& b, int32_t e, int32_t depth, uint64_t& mask, uint64_t& value );

	int32_t real16_fold ( builder& b, int32_t e );

}
