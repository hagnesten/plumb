#pragma once

#include "base/types/types.h"

namespace wasm {

	enum class kind : uint8_t {

		NONE,
		BLOCK,
		DEPTH,
		TARGETS,
		FUNCTION,
		TYPE,
		TABLE,
		LOCAL,
		GLOBAL,
		MEMORY,
		MEMARG,
		I32,
		I64,
		F32,
		F64,
		VALUES,
		HEAP,
		LANE,
		V128,
		SHUFFLE,
		DATA,
		ELEM,
		TAG,
		CATCHES,
		TYPEDEF,
		FIELD,
		NUMBER,
		REFTYPE,
		STRING,

	};

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	enum class role : uint8_t {

		PLAIN,
		BLOCK,
		LOOP,
		IF,
		ELSE,
		END,
		TRY,
		CATCH,
		DELEGATE,
		TRY_TABLE,
		BREAK,
		BREAK_IF,
		BREAK_TABLE,
		RETURN,
		CALL,
		TAIL,
		STOP,
		LOCALS,

	};

	struct operand {

		kind type = kind::NONE;
		uint32_t index = 0;
		uint32_t count = 0;
		uint32_t at = 0;
		int64_t value = 0;
		uint64_t extra = 0;

	};

	struct instruction {

		uint64_t address = 0;
		const uint8_t* bytes = nullptr;
		const void* names = nullptr;
		const char* name = nullptr;
		uint32_t opcode = 0;
		uint32_t length = 0;
		uint64_t target = 0;
		role kind = role::PLAIN;
		flow control = flow::NONE;
		uint8_t count = 0;
		bool resolved = false;
		operand operands [ 3 ];

		bool valid ( ) const {

			return name != nullptr;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		bool direct ( ) const;

	};

	const char* value_name ( int64_t code );

}
