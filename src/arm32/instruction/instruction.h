#pragma once

#include "base/types/types.h"

namespace arm32 {

	enum class mode : uint8_t {

		ARM,
		THUMB,

	};

	enum class kind : uint8_t {

		NONE,
		REG,
		FP,
		SCALAR,
		LIST,
		VLIST,
		IMM,
		FLOAT,
		MEM,
		LABEL,
		COND,
		NAME,
		COPROC,
		CONTROL,
		OPTION,

	};

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	enum class bank : uint8_t {

		NONE,
		R,
		S,
		D,
		Q,

	};

	enum class shift : uint8_t {

		NONE,
		LSL,
		LSR,
		ASR,
		ROR,
		RRX,

	};

	enum class addressing : uint8_t {

		OFFSET,
		PRE,
		POST,

	};

	struct operand {

		kind type = kind::NONE;
		bank size = bank::NONE;
		uint8_t reg = 0;
		shift modifier = shift::NONE;
		uint8_t amount = 0;
		bool shift_register = false;
		uint8_t shift_reg = 0;
		addressing mode = addressing::OFFSET;
		bool has_index = false;
		uint8_t index = 0;
		bool subtract = false;
		bool writeback = false;
		bool user = false;
		bool negative_zero = false;
		bool plain = false;
		bool reference = false;
		bool has_lane = false;
		bool all_lanes = false;
		uint8_t lane = 0;
		uint8_t count = 0;
		uint8_t stride = 1;
		uint16_t align = 0;
		uint16_t mask = 0;
		int64_t value = 0;
		const char* text = nullptr;

		bool memory ( ) const {

			return type == kind::MEM;

		}

	};

	struct instruction {

		uint64_t address = 0;
		uint32_t code = 0;
		char name [ 24 ] = { };
		uint8_t length = 0;
		uint8_t count = 0;
		flow control = flow::NONE;
		uint8_t condition = 0xFF;
		bool thumb = false;
		bool flags = false;
		uint8_t it = 0;
		operand operands [ 6 ];

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		bool conditional ( ) const {

			return condition < 14;

		}

		uint64_t target ( ) const;

		bool direct ( ) const;

		bool memory_target ( uint64_t& result ) const;

	};

}
