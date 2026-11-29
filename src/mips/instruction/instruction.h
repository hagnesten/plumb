#pragma once

#include "base/types/types.h"

namespace mips {

	enum class kind : uint8_t {

		NONE,
		REG,
		FREG,
		CREG,
		FCC,
		IMM,
		MEM,
		INDEX,
		LABEL,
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

	struct variant {

		bool wide = false;
		bool big = true;
		bool release6 = false;

	};

	struct operand {

		kind type = kind::NONE;
		uint8_t reg = 0;
		uint8_t index = 0;
		int64_t value = 0;
		const char* text = nullptr;

		bool memory ( ) const {

			return type == kind::MEM || type == kind::INDEX;

		}

	};

	struct instruction {

		uint64_t address = 0;
		uint32_t code = 0;
		char name [ 16 ] = { };
		uint8_t length = 4;
		uint8_t count = 0;
		flow control = flow::NONE;
		bool delay = false;
		bool likely = false;
		bool wide = false;
		bool release6 = false;
		operand operands [ 5 ];

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		uint64_t next ( ) const {

			return address + 4;

		}

		uint64_t resume ( ) const {

			return address + ( delay ? 8 : 4 );

		}

		uint64_t target ( ) const;

		bool direct ( ) const;

		bool memory_target ( uint64_t& result ) const;

	};

}
