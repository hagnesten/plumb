#pragma once

#include "loader/crash/unwind/state/state.h"

namespace loader {

	extern const int32_t crash_windows_slots [ 16 ];

	bool crash_pe_directory ( const crash_view& view, uint64_t base, int32_t index, uint32_t& rva, uint32_t& size );

	bool crash_pe_function ( const crash_view& view, uint64_t base, uint64_t lookup, uint32_t entry_size, uint64_t& entry );

	bool crash_x64_epilog ( const crash_view& view, uint64_t pc, uint64_t begin, uint64_t end, crash_regs& regs );

	bool crash_x64_codes ( const crash_view& view, uint64_t base, uint32_t unwind, uint64_t offset, crash_regs& regs, bool& machine_frame, int32_t depth );

	int32_t crash_unwind_x64 ( const crash_view& view, uint64_t base, uint64_t lookup, bool first, crash_regs& regs );

}
