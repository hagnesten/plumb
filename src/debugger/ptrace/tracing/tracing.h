#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace debugger::trace {

	constexpr int64_t run_trace_limit = 5000000;

	void trace_text ( base::list < char >& out, const char* text );

	void trace_line ( int32_t id, uint64_t* prior, base::list < char >& out );

	void run_trace ( int32_t id );

}