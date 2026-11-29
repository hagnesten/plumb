#pragma once

#include "base/types/types.h"

namespace riscv {

	enum class kind : uint8_t {

		NONE,
		REG,
		FREG,
		VREG,
		IMM,
		MEM,
		LABEL,
		CSR,
		FENCE,
		ROUND,
		VTYPE,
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

	struct operand {

		kind type = kind::NONE;
		uint8_t reg = 0;
		bool bare = false;
		int64_t value = 0;
		const char* text = nullptr;

		bool memory ( ) const {

			return type == kind::MEM;

		}

	};

	struct instruction {

		uint64_t address = 0;
		uint32_t code = 0;
		uint32_t base = 0;
		char name [ 24 ] = { };
		uint8_t length = 0;
		uint8_t count = 0;
		uint8_t xlen = 64;
		flow control = flow::NONE;
		operand operands [ 6 ];

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		bool compressed ( ) const {

			return length == 2;

		}

		uint64_t next ( ) const {

			return address + ( length ? length : 2 );

		}

		uint64_t target ( ) const;

		bool direct ( ) const;

		bool memory_target ( uint64_t& result ) const;

	};

	bool pair_target ( const instruction& high, const instruction& low, uint64_t& result );

	uint32_t pair_field ( uint32_t code, int32_t low, int32_t width );

	int64_t pair_signed_field ( uint64_t value, int32_t width );

}
