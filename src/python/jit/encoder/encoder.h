#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace python {

	enum jit_register : int32_t {

		RAX,
		RCX,
		RDX,
		RBX,
		RSP,
		RBP,
		RSI,
		RDI,
		R8,
		R9,
		R10,
		R11,
		R12,
		R13,
		R14,
		R15,

	};

	enum jit_condition : int32_t {

		CC_OVERFLOW = 0,
		CC_NO_OVERFLOW = 1,
		CC_BELOW = 2,
		CC_ABOVE_EQUAL = 3,
		CC_EQUAL = 4,
		CC_NOT_EQUAL = 5,
		CC_BELOW_EQUAL = 6,
		CC_ABOVE = 7,
		CC_SIGN = 8,
		CC_NOT_SIGN = 9,
		CC_LESS = 12,
		CC_GREATER_EQUAL = 13,
		CC_LESS_EQUAL = 14,
		CC_GREATER = 15,

	};

	enum jit_alu : uint8_t {

		ALU_ADD = 0x01,
		ALU_OR = 0x09,
		ALU_AND = 0x21,
		ALU_SUB = 0x29,
		ALU_XOR = 0x31,
		ALU_CMP = 0x39,
		ALU_TEST = 0x85,

	};

	struct jit_label {

		int32_t position = -1;
		base::list < int32_t > fixups;

	};

	class encoder {

	public:

		base::list < uint8_t > code;
		base::list < jit_label > labels;

		void byte ( uint8_t item );

		void dword ( uint32_t item );

		void qword ( uint64_t item );

		int32_t label ( );

		void bind ( int32_t id );

		void jump ( int32_t id );

		void branch ( int32_t condition, int32_t id );

		bool finish ( );

		void move_immediate ( int32_t reg, uint64_t item );

		void move ( int32_t target, int32_t source );

		void load ( int32_t reg, int32_t base_reg, int32_t displacement );

		void store ( int32_t base_reg, int32_t displacement, int32_t reg );

		void address ( int32_t reg, int32_t base_reg, int32_t displacement );

		void compare_byte ( int32_t base_reg, int32_t displacement, uint8_t item );

		void store_byte ( int32_t base_reg, int32_t displacement, uint8_t item );

		void load_byte ( int32_t reg, int32_t base_reg, int32_t displacement );

		void store_dword ( int32_t base_reg, int32_t displacement, uint32_t item );

		void compare_dword ( int32_t reg, int32_t item );

		void alu ( uint8_t opcode, int32_t target, int32_t source );

		void compare_memory ( int32_t reg, int32_t base_reg, int32_t displacement );

		void multiply ( int32_t target, int32_t source );

		void negate ( int32_t reg );

		void sign_extend ( );

		void divide ( int32_t reg );

		void decrement ( int32_t reg );

		void increment_memory ( int32_t base_reg, int32_t displacement );

		void add_immediate ( int32_t reg, int32_t item );

		void call_absolute ( const void* target );

		void push ( int32_t reg );

		void pop ( int32_t reg );

		void ret ( );

	private:

		void rex ( bool wide, int32_t reg, int32_t base_reg, bool force );

		void memory_operand ( int32_t reg, int32_t base_reg, int32_t displacement );

		void register_operand ( int32_t reg, int32_t rm );

	};

}
