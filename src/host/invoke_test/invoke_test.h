#pragma once

#include "base/types/types.h"
#include "debugger/control/session/session.h"
#include "debugger/taps/invoke/invoke.h"

namespace host {

	bool invoke_test_mode ( );

	debugger::call_report invoke_and_wait ( const debugger::call_request& request, debugger::snapshot& after, uint32_t serial );

	uint32_t other_thread_of ( uint32_t process_id, uint32_t avoid );

	uint64_t system_function ( const wchar_t* module, const char* name );

}