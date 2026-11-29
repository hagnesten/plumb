#pragma once

#include "loader/crash/unwind/state/state.h"

namespace loader {

	bool crash_arm64_restore ( const crash_view& view, crash_regs& regs, int32_t slot, uint64_t address );

	bool crash_arm64_packed ( const crash_view& view, uint32_t data, crash_regs& regs );

	bool crash_arm64_codes ( const crash_view& view, uint64_t codes, uint64_t length, crash_regs& regs );

	int32_t crash_unwind_arm64 ( const crash_view& view, uint64_t base, uint64_t lookup, bool first, crash_regs& regs );

}
