#pragma once

#include "base/types/types.h"
#include "base/text/text.h"
#include "x86/assembler/assembler.h"

namespace debugger {

	constexpr int32_t patch_room = 32;

	constexpr int32_t patch_cave_room = 512;

	enum class patch_kind : int32_t {

		NOP,
		JUMP,
		INJECT,
		BYTES,

	};

	struct patch_plan {

		uint64_t address = 0;
		uint8_t original [ patch_room ] = { };
		uint8_t patched [ patch_room ] = { };
		int32_t length = 0;
		uint8_t cave [ patch_cave_room ] = { };
		int32_t cave_length = 0;
		uint64_t cave_address = 0;

	};

	struct empty_names : x86::resolver {

		bool lookup ( const wchar_t* name, uint64_t& value ) override {

			return false;

		}

	};

	int32_t instruction_span ( const uint8_t* code, int32_t size, uint64_t address, int32_t wanted, bool& relocatable );

	bool plan_nop ( const uint8_t* code, int32_t size, uint64_t address, int32_t count, patch_plan& out, base::text& why );

	bool plan_jump ( const uint8_t* code, int32_t size, uint64_t address, uint64_t target, patch_plan& out, base::text& why );

	bool plan_bytes ( const uint8_t* code, int32_t size, uint64_t address, const uint8_t* bytes, int32_t count, patch_plan& out, base::text& why );

	bool plan_inject ( const uint8_t* code, int32_t size, uint64_t address, uint64_t cave, const wchar_t* snippet, bool replace, patch_plan& out, base::text& why );

	int32_t assemble_snippet ( const wchar_t* text, uint64_t address, uint8_t* out, int32_t room, base::text& why );

	int32_t write_jump ( uint64_t from, uint64_t target, uint8_t* out );

}