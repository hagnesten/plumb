#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "debugger/traps/specs/specs.h"

namespace debugger {

	constexpr int32_t trace_event_limit = 4000;

	constexpr int32_t trace_function_limit = 16;

	struct trace_function {

		uint64_t rva = 0;
		base::text name;
		base::text arguments;
		base::text result;
		base::text condition;
		int64_t calls = 0;

	};

	struct trace_event {

		uint64_t serial = 0;
		uint32_t thread = 0;
		int32_t function = -1;
		base::text line;

	};

	struct trace_pending {

		uint32_t thread = 0;
		uint64_t return_address = 0;
		uint64_t stack = 0;
		int32_t function = -1;
		base::text prefix;

	};

	extern base::list < trace_function > trace_functions;

	extern base::list < trace_event > trace_events;

	extern base::list < trace_pending > trace_waiting;

	extern uint64_t trace_serial;

	void set_trace_functions ( const trace_function* items, int32_t count );

	void resolve_calls ( base::list < spec_address >& out );

	bool trace_entered ( int32_t index, uint64_t at, void* thread );

	bool trace_returned ( uint64_t at, void* thread );

	int32_t read_trace ( base::list < trace_event >& out, uint64_t after, base::list < int64_t >& counts );

	void clear_trace ( );

}