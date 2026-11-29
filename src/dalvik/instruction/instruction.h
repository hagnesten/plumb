#pragma once

#include "base/types/types.h"

namespace dalvik {

	enum class kind : uint8_t {

		NONE,
		REG,
		LIST,
		RANGE,
		LITERAL,
		WIDE,
		BRANCH,
		STRING,
		TYPE,
		FIELD,
		METHOD,
		PROTO,
		CALL_SITE,
		METHOD_HANDLE,
		KEY,
		ELEMENT,
		COUNT,

	};

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	enum class format : uint8_t {

		F10X,
		F12X,
		F11N,
		F11X,
		F10T,
		F20T,
		F22X,
		F21T,
		F21S,
		F21H,
		F21C,
		F23X,
		F22B,
		F22T,
		F22S,
		F22C,
		F30T,
		F32X,
		F31I,
		F31T,
		F31C,
		F35C,
		F3RC,
		F45CC,
		F4RCC,
		F51L,
		PAYLOAD,

	};

	enum class piece : uint8_t {

		NONE,
		PACKED_HEAD,
		PACKED_CASE,
		SPARSE_HEAD,
		SPARSE_KEY,
		SPARSE_TARGET,
		ARRAY_HEAD,
		ARRAY_ITEM,

	};

	struct operand {

		kind type = kind::NONE;
		uint8_t count = 0;
		uint8_t width = 0;
		uint16_t reg = 0;
		uint16_t regs [ 5 ] = { };
		uint32_t index = 0;
		int64_t value = 0;

	};

	struct instruction {

		uint64_t address = 0;
		const void* names = nullptr;
		const char* name = nullptr;
		uint16_t opcode = 0;
		uint32_t length = 0;
		format shape = format::F10X;
		piece part = piece::NONE;
		flow control = flow::NONE;
		bool conditional = false;
		uint8_t count = 0;
		operand operands [ 4 ];

		bool valid ( ) const {

			return name != nullptr;

		}

		uint64_t next ( ) const {

			return address + length;

		}

		bool direct ( ) const;

		uint64_t target ( ) const;

		uint64_t payload ( ) const;

	};

}
