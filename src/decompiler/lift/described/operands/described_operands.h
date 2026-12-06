#pragma once

#include "decompiler/lift/described/rules/described_rules.h"
#include "isa/instruction/instruction.h"

namespace decompiler {

	enum class dkind : uint8_t {

		NONE,
		REG,
		IMM,
		MEM,
		LIST,
		OTHER,

	};

	struct doperand {

		dkind kind = dkind::NONE;
		int32_t reg = -1;
		int32_t index = -1;
		int64_t value = 0;
		bool hashed = false;
		bool post = false;
		bool pre = false;
		int64_t step = 0;

	};

	constexpr int32_t described_operand_room = 4;

	struct dins {

		uint64_t address = 0;
		uint64_t target = 0;
		uint8_t length = 0;
		bool direct = false;
		bool sets_flags = false;
		::isa::flow control = ::isa::flow::NONE;
		const drule* rule = nullptr;
		doperand ops [ described_operand_room ];
		int32_t count = 0;
		::isa::instruction raw;

	};

	bool described_operand ( const dcpu& cpu, const char* text, int32_t length, doperand& out );

	bool described_parse ( const dcpu& cpu, const ::isa::instruction& ins, dins& out );

}