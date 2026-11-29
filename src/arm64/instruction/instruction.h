#pragma once

#include "base/types/types.h"

namespace arm64 {

	enum class kind : uint8_t {

		NONE,
		REG,
		VECTOR,
		ELEMENT,
		LIST,
		IMM,
		FLOAT,
		MEM,
		LABEL,
		COND,
		SYSREG,
		CONTROL,
		NAME,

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
		X,
		W,
		B,
		H,
		S,
		D,
		Q,
		V,

	};

	enum class shift : uint8_t {

		NONE,
		LSL,
		LSR,
		ASR,
		ROR,
		MSL,
		UXTB,
		UXTH,
		UXTW,
		UXTX,
		SXTB,
		SXTH,
		SXTW,
		SXTX,

	};

	enum class layout : uint8_t {

		NONE,
		B8,
		B16,
		H4,
		H8,
		S2,
		S4,
		D1,
		D2,
		Q1,
		B4,
		H2,

	};

	enum class addressing : uint8_t {

		OFFSET,
		PRE,
		POST,
		REGISTER,
		POST_REGISTER,

	};

	struct operand {

		kind type = kind::NONE;
		bank size = bank::NONE;
		uint8_t reg = 0;
		bool stack = false;
		layout form = layout::NONE;
		uint8_t lane = 0;
		bool indexed = false;
		uint8_t count = 0;
		shift modifier = shift::NONE;
		uint8_t amount = 0;
		bool explicit_amount = false;
		addressing mode = addressing::OFFSET;
		uint8_t index = 0;
		bank index_size = bank::NONE;
		bool plain = false;
		int64_t value = 0;
		const char* text = nullptr;

		bool memory ( ) const {

			return type == kind::MEM;

		}

	};

	struct instruction {

		uint64_t address = 0;
		uint32_t code = 0;
		char name [ 16 ] = { };
		uint8_t length = 0;
		uint8_t count = 0;
		flow control = flow::NONE;
		uint8_t condition = 0xFF;
		operand operands [ 5 ];

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		uint64_t next ( ) const {

			return address + 4;

		}

		uint64_t target ( ) const;

		bool direct ( ) const;

		bool memory_target ( uint64_t& result ) const;

	};

}
