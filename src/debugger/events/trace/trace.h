#pragma once

#include "base/types/types.h"

namespace debugger {

	constexpr int64_t trace_limit = 5000000;

	void begin_trace ( void* thread );

	void trace_line ( void* thread );

	bool trace_step ( void* thread, wchar_t* note );

	void end_trace ( wchar_t* note );

	void trace_text ( const char* text );

}
