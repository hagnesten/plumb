#pragma once

#include "base/types/types.h"

namespace bytecode {

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	struct instruction {

		const char* name = nullptr;
		uint32_t length = 0;
		uint32_t opcode = 0;
		int64_t argument = 0;
		flow control = flow::NONE;
		bool labeled = false;
		bool has_operand = false;
		uint64_t target = 0;
		wchar_t text [ 192 ] = { };

	};

	struct python_op {

		uint8_t code;
		const char* name;
		uint8_t cache;
		uint8_t kind;

	};

	struct lua_op {

		const char* name;
		uint8_t format;
		uint8_t kind;
		uint8_t flags;

	};

	enum lua_format : uint8_t {

		LF_A,
		LF_AB,
		LF_AC,
		LF_ABC,
		LF_ABX,
		LF_ASBX,
		LF_SBX,
		LF_AX,
		LF_SJ,
		LF_NONE,
		LF_AD,
		LF_AJ

	};

	enum lua_kind : uint8_t {

		LU_NONE,
		LU_JUMP,
		LU_SKIP,
		LU_BOOL,
		LU_LOOP,
		LU_PREP,
		LU_SJUMP,
		LU_BACK,
		LU_FORPREP,
		LU_TFORPREP,
		LU_RETURN,
		LU_TAIL,
		LU_CALL,
		LU_FALSESKIP,
		LU_MARK,
		LU_CLOSURE

	};

	enum lua_flag : uint8_t {

		LK_SB = 1,
		LK_SC = 2,
		LK_KB = 4,
		LK_KC = 8,
		LK_RKB = 16,
		LK_RKC = 32,
		LK_KX = 64,
		LK_K = 128,
		LJ_STR = 1,
		LJ_NUM = 2,
		LJ_PRI = 4,
		LJ_GC = 8,
		LJ_SIGNED = 16,
		LJ_ON_C = 32

	};

	enum python_kind : uint8_t {

		PY_NONE,
		PY_CONST,
		PY_NAME,
		PY_LOCAL,
		PY_FREE,
		PY_FORWARD,
		PY_BACKWARD,
		PY_ABSOLUTE,
		PY_COMPARE,
		PY_GLOBAL,
		PY_ATTR,
		PY_BINARY,
		PY_PAIR,
		PY_SUPER,
		PY_RETURN,
		PY_RAISE,
		PY_CALL,
		PY_ARGUMENT,
		PY_FORWARD_BRANCH,
		PY_BACKWARD_BRANCH,
		PY_ABSOLUTE_BRANCH

	};

}