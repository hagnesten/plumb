#pragma once

#include "base/types/types.h"
#include "debugger/control/session/session.h"
#include "debugger/patches/runtime/runtime.h"

namespace host {

	bool patch_test_mode ( );

	int32_t call_result ( uint64_t function, uint64_t first, uint64_t second, debugger::snapshot& state, uint32_t& serial, bool& ok );

}