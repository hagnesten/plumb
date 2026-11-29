#pragma once

#include "base/types/types.h"

namespace cil {

	enum class operand : uint8_t {

		NONE,
		BRANCH8,
		BRANCH32,
		INT8,
		UINT8,
		INT32,
		INT64,
		REAL4,
		REAL8,
		METHOD,
		FIELD,
		TYPE,
		TOKEN,
		STRING,
		SIGNATURE,
		VAR8,
		VAR16,
		SWITCH,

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
		uint32_t length = 0;
		uint16_t code = 0;
		const char* name = nullptr;
		operand kind = operand::NONE;
		flow control = flow::NONE;
		int64_t value = 0;
		double real = 0.0;
		uint32_t token = 0;
		uint32_t cases = 0;
		const uint8_t* table = nullptr;

		bool valid ( ) const {

			return name != nullptr;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		bool labeled ( ) const {

			return kind == operand::BRANCH8 || kind == operand::BRANCH32;

		}

		bool tokened ( ) const {

			return kind == operand::METHOD || kind == operand::FIELD || kind == operand::TYPE || kind == operand::TOKEN || kind == operand::STRING || kind == operand::SIGNATURE;

		}

		uint64_t target ( ) const;

		uint64_t case_target ( uint32_t index ) const;

	};

	extern const opcode one_byte [ 256 ];

	extern const opcode two_byte [ 32 ];

	uint32_t token_table ( uint32_t token );

	uint32_t token_row ( uint32_t token );

}
