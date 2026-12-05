#pragma once

#include "ui/core/app/app.h"
#include "x86/assembler/assembler.h"
#include "isa/assembler/assembler.h"

namespace ui {

	struct stack_write {

		int64_t disp;
		int32_t size;
		uint64_t value;
		uint64_t address;
		int32_t base;

	};

	struct assembler_names : x86::resolver {

		const app* owner = nullptr;

		bool lookup ( const wchar_t* name, uint64_t& value ) override {

			return owner->parse_address ( name, value );

		}

	};

	void assembler_bases ( const loader::binary& source, const analysis::database* data, uint64_t address, uint64_t& code_base, uint64_t& data_base );

	int32_t described_assemble ( const app& owner, const isa::description& cpu, uint64_t address, const wchar_t* text, uint8_t* bytes, int32_t room );

}