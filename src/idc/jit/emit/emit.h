#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

#if defined ( __x86_64__ ) && !defined ( _WIN32 )
#define IDC_JIT_ABI __attribute__ ( ( ms_abi ) )
#else
#define IDC_JIT_ABI
#endif

namespace idc {

	enum jit_reg : int32_t {

		REG_RAX = 0,
		REG_RCX = 1,
		REG_RDX = 2,
		REG_RSP = 4,
		REG_R8 = 8,
		REG_R12 = 12,
		REG_R13 = 13,
		REG_R14 = 14,
		REG_R15 = 15,

	};

	enum jit_cc : int32_t {

		CC_ALWAYS = -1,
		CC_EQUAL = 4,
		CC_NOT_EQUAL = 5,
		CC_LESS = 12,
		CC_GREATER_EQUAL = 13,
		CC_LESS_EQUAL = 14,
		CC_GREATER = 15,

	};

	struct jit_mark {

		int32_t position = -1;
		base::list < int32_t > fixups;

	};

	struct emitter {

		base::list < uint8_t > code;
		base::list < jit_mark > marks;

		void byte ( uint8_t value );

		void bytes ( const uint8_t* list, int32_t count );

		void dword ( uint32_t value );

		void qword ( uint64_t value );

		int32_t mark ( );

		void bind ( int32_t id );

		void jump ( int32_t condition, int32_t id );

		void move_immediate ( int32_t reg, uint64_t value );

		void load ( int32_t reg, int32_t base_reg, int32_t displacement );

		void store ( int32_t reg, int32_t base_reg, int32_t displacement );

		void load_byte ( int32_t reg, int32_t base_reg, int32_t displacement );

		void compare_byte ( int32_t base_reg, int32_t displacement, uint8_t value );

		void move ( int32_t target, int32_t source );

		void push ( int32_t reg );

		void pop ( int32_t reg );

		void call ( const void* target );

		void set_condition ( int32_t condition );

		bool finish ( );

	};

	void memory_operand ( emitter& out, int32_t reg, int32_t base_reg, int32_t displacement );

}