#pragma once

#include "debugger/control/session/session.h"
#include "debugger/ptrace/calls/calls.h"
#include "loader/crash/unwind/state/state.h"

namespace debugger::trace {

	struct live_module {

		uint64_t base = 0;
		uint64_t end = 0;
		uint64_t header = 0;
		bool probed = false;
		loader::crash_module module;

	};

	uint64_t eh_frame_header ( const loader::crash_view& view, uint64_t base );

	void user_to_dwarf ( const user_registers& in, loader::crash_regs& out );

	int32_t walk_live ( int32_t thread, frame_entry* out, int32_t room );

	bool function_begin ( uint64_t address, uint64_t& begin );

}