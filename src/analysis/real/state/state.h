#pragma once

#include "loader/binary/binary.h"
#include "x86/instruction/instruction.h"

namespace analysis {

	struct real_regs {

		uint16_t value [ 14 ] = { };
		uint16_t known = 0;
		uint16_t stack [ 8 ] = { };
		uint8_t stack_known = 0;
		uint8_t depth = 0;

	};

	struct real_assume {

		uint64_t address = 0;
		real_regs regs;

	};

	struct real_pending {

		uint64_t address = 0;
		real_regs regs;
		x86::instruction ring [ 8 ];
		int32_t ring_count = 0;
		uint64_t taken = ~0ull;

	};

	struct real_pointer_arg {

		uint8_t vector;
		int16_t function;
		uint8_t segment;
		uint8_t offset;
		uint8_t use;

	};

	enum real_use : uint8_t {

		REAL_READ = 0,
		REAL_WRITE = 1,
		REAL_CODE = 2,

	};

	constexpr int32_t real_slot_es = 8;

	constexpr int32_t real_slot_cs = 9;

	constexpr int32_t real_slot_ss = 10;

	constexpr int32_t real_slot_ds = 11;

	constexpr uint16_t real_general = 0x00FF;

	extern const real_pointer_arg real_pointer_args [ ];

	extern const int32_t real_pointer_arg_count;

	int32_t real_slot ( uint8_t reg );

	bool real_high ( uint8_t reg );

	bool real_get ( const real_regs& regs, uint8_t reg, uint32_t& value );

	void real_put ( real_regs& regs, uint8_t reg, bool known, uint32_t value );

	void real_forget ( real_regs& regs, int32_t slot );

	bool real_segment_value ( const real_regs& regs, uint8_t segment, uint16_t& value );

	uint8_t real_segment_of ( const x86::instruction& ins, const x86::operand& item );

	bool real_offset ( const real_regs& regs, const x86::operand& item, uint32_t& offset );

	bool real_address ( const real_regs& regs, const x86::instruction& ins, const x86::operand& item, uint64_t& linear );

	bool real_string_ops ( const x86::instruction& ins, bool& source, bool& target );

	bool real_string_address ( const real_regs& regs, const x86::instruction& ins, bool target, uint64_t& linear );

	void real_push ( real_regs& regs, bool known, uint16_t value );

	bool real_pop ( real_regs& regs, uint16_t& value );

	bool real_arith ( x86::mnemonic name, uint32_t left, uint32_t right, uint32_t mask, uint32_t& result );

	void real_clobber_call ( real_regs& regs );

	void real_clobber_interrupt ( real_regs& regs, uint8_t vector, int32_t function );

	void real_step ( real_regs& regs, const x86::instruction& ins );

	uint64_t real_code_base ( const loader::binary& file, uint64_t linear );

	uint64_t real_next ( const x86::instruction& ins, uint64_t cs_base );

	bool real_decode ( const loader::binary& file, const uint8_t* bytes, size_t available, uint64_t linear, uint64_t cs_base, x86::instruction& out );

	bool real_fetch ( const loader::binary& file, uint64_t linear, x86::instruction& out );

	bool real_read ( const loader::binary& file, uint64_t linear, int32_t size, uint32_t& value );

	void real_initial ( const loader::binary& file, uint64_t linear, bool entry, const real_regs* program, real_regs& out );

	bool real_auto_data ( const loader::binary& file, uint16_t& paragraph );

	void real_program ( const loader::binary& file, real_regs& out );

	const real_assume* real_find ( const base::list < real_assume >& items, uint64_t address );

}
