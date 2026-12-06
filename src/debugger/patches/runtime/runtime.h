#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "debugger/patches/plan/plan.h"

namespace debugger {

	constexpr int32_t patch_cave_size = 4096;

	struct patch_spec {

		base::text name;
		patch_kind kind = patch_kind::NOP;
		uint64_t rva = 0;
		int32_t count = 0;
		uint64_t target_rva = 0;
		base::text snippet;
		bool replace = false;
		uint8_t bytes [ patch_room ] = { };
		int32_t byte_count = 0;
		bool enabled = false;
		bool applied = false;
		uint64_t cave = 0;
		uint8_t original [ patch_room ] = { };
		int32_t original_length = 0;
		base::text status;

	};

	uint64_t allocate_cave ( uint64_t hint, int32_t size );

	bool apply_patch ( patch_spec& spec, uint64_t image_base, base::text& why );

	bool revert_patch ( patch_spec& spec, uint64_t image_base, base::text& why );

	const wchar_t* patch_kind_name ( patch_kind kind );

	void format_patch ( const patch_spec& spec, base::writer& out );

	bool parse_patch ( const wchar_t* line, patch_spec& out );

}