#pragma once

#include "base/types/types.h"
#include "mips/instruction/instruction.h"

namespace mips {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, variant mode = variant ( ) );

	extern const char* const float_conditions [ 16 ];

	extern const char* const compare_conditions [ 32 ];

	uint32_t bits ( uint32_t code, int32_t low, int32_t width );

	int64_t sign_extend ( uint64_t value, int32_t width );

	void set_name ( instruction& out, const char* text );

	void append_name ( instruction& out, const char* text );

	operand& add ( instruction& out, kind type );

	operand& add_reg ( instruction& out, uint32_t number );

	operand& add_freg ( instruction& out, uint32_t number );

	operand& add_creg ( instruction& out, uint32_t number );

	operand& add_fcc ( instruction& out, uint32_t number );

	operand& add_imm ( instruction& out, int64_t value );

	operand& add_memory ( instruction& out, uint32_t base, int64_t offset );

	operand& add_index ( instruction& out, uint32_t index, uint32_t base );

	operand& add_label ( instruction& out, uint64_t target );

	uint64_t mask_address ( const instruction& out, uint64_t value );

	void add_branch ( instruction& out, int64_t offset, flow control, bool delay );

	void set_control ( instruction& out, flow control, bool delay );

	void three ( instruction& out, const char* name, uint32_t a, uint32_t b, uint32_t c );

	void two ( instruction& out, const char* name, uint32_t a, uint32_t b );

	bool primary ( uint32_t code, instruction& out );

	bool special ( uint32_t code, instruction& out );

	bool special_shift ( uint32_t code, instruction& out );

	bool special_jump ( uint32_t code, instruction& out );

	bool special_multiply ( uint32_t code, instruction& out );

	bool special_trap ( uint32_t code, instruction& out );

	bool regimm ( uint32_t code, instruction& out );

	bool special2 ( uint32_t code, instruction& out );

	bool special3 ( uint32_t code, instruction& out );

	bool bit_field ( uint32_t code, instruction& out );

	bool shuffle ( uint32_t code, instruction& out );

	bool immediate ( uint32_t code, instruction& out );

	bool branch ( uint32_t code, instruction& out );

	bool compact_branch ( uint32_t code, instruction& out );

	bool pc_relative ( uint32_t code, instruction& out );

	bool memory ( uint32_t code, instruction& out );

	bool coprocessor0 ( uint32_t code, instruction& out );

	bool coprocessor1 ( uint32_t code, instruction& out );

	bool float_arithmetic ( uint32_t code, instruction& out );

	bool float_release6 ( uint32_t code, instruction& out );

	bool coprocessor1x ( uint32_t code, instruction& out );

	bool coprocessor2 ( uint32_t code, instruction& out );

}
