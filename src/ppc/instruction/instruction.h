#pragma once

#include "base/types/types.h"

namespace ppc {

	enum class kind : uint8_t {

		NONE,
		REG,
		RA0,
		FREG,
		VREG,
		VSREG,
		CRF,
		CRB,
		IMM,
		MEM,
		LABEL,
		NAME,
		ACC,
		VSPAIR,

	};

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	struct variant {

		bool wide = false;
		bool big = true;

	};

	struct operand {

		kind type = kind::NONE;
		uint8_t reg = 0;
		int64_t value = 0;
		const char* text = nullptr;

		bool memory ( ) const {

			return type == kind::MEM;

		}

	};

	struct instruction {

		uint64_t address = 0;
		uint32_t code = 0;
		uint32_t prefix = 0;
		char name [ 16 ] = { };
		uint8_t length = 4;
		uint8_t count = 0;
		flow control = flow::NONE;
		bool conditional = false;
		bool wide = false;
		bool relative = false;
		operand operands [ 6 ];

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		uint64_t target ( ) const;

		bool direct ( ) const;

	};

}
