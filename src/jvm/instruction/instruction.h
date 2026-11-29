#pragma once

#include "base/types/types.h"

namespace jvm {

	enum class operand : uint8_t {

		NONE,
		INT8,
		INT16,
		POOL8,
		POOL16,
		LOCAL,
		INCREMENT,
		BRANCH16,
		BRANCH32,
		ARRAY,
		POOL_COUNT,
		DYNAMIC,
		DIMENSIONS,
		TABLE,
		LOOKUP,
		WIDE,

	};

	enum class flow : uint8_t {

		NONE,
		CALL,
		JUMP,
		BRANCH,
		RETURN,
		STOP,
		SWITCH,

	};

	struct opcode {

		const char* name;
		operand kind;
		flow control;

	};

	struct instruction {

		uint64_t address = 0;
		uint64_t origin = 0;
		uint32_t length = 0;
		uint8_t code = 0;
		bool wide = false;
		const char* name = nullptr;
		operand kind = operand::NONE;
		flow control = flow::NONE;
		int32_t value = 0;
		int32_t extra = 0;
		uint32_t index = 0;
		int32_t low = 0;
		int32_t high = 0;
		int32_t fallback = 0;
		uint32_t cases = 0;
		const uint8_t* table = nullptr;

		bool valid ( ) const {

			return name != nullptr;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		uint32_t offset ( ) const {

			return static_cast < uint32_t > ( address - origin );

		}

		bool labeled ( ) const {

			return kind == operand::BRANCH16 || kind == operand::BRANCH32;

		}

		bool pooled ( ) const {

			return kind == operand::POOL8 || kind == operand::POOL16 || kind == operand::POOL_COUNT || kind == operand::DYNAMIC || kind == operand::DIMENSIONS;

		}

		uint64_t target ( ) const;

		uint64_t fallback_target ( ) const;

		uint64_t case_target ( uint32_t index ) const;

		int32_t case_key ( uint32_t index ) const;

	};

	extern const opcode opcodes [ 256 ];

	extern const char* const array_types [ 12 ];

	int32_t big32 ( const uint8_t* at );

}
