#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace debugger {

	constexpr int32_t call_argument_limit = 12;

	constexpr int32_t call_context_room = 1280;

	enum class argument_kind : int32_t {

		INTEGER,
		DOUBLE,
		SINGLE,
		ANSI,
		WIDE,

	};

	enum class call_state : int32_t {

		IDLE,
		PENDING,
		RUNNING,
		RETURNED,
		CRASHED,
		CANCELLED,
		REFUSED,

	};

	struct call_argument {

		argument_kind kind = argument_kind::INTEGER;
		uint64_t bits = 0;
		base::text text;

	};

	struct call_request {

		uint32_t thread = 0;
		uint64_t function = 0;
		call_argument arguments [ call_argument_limit ];
		int32_t count = 0;

	};

	struct call_report {

		call_state state = call_state::IDLE;
		uint32_t thread = 0;
		uint64_t function = 0;
		uint64_t rax = 0;
		uint64_t xmm0 = 0;
		uint32_t code = 0;
		uint64_t fault_at = 0;
		uint64_t fault_address = 0;
		uint64_t serial = 0;
		base::text note;

	};

	extern call_request call_current;

	extern call_report call_last;

	extern uint64_t call_serial;

	extern volatile long call_cancel;

	extern base::list < uint64_t > call_allocations;

	extern base::list < unsigned long > call_suspended;

	extern uint64_t call_return;

	extern unsigned long call_thread;

	alignas ( 16 ) extern uint8_t call_saved [ call_context_room ];

	bool request_call ( const call_request& request, base::text& why );

	call_report read_call ( );

	void cancel_call ( );

	bool call_running ( );

	bool call_cancel_pending ( );

	bool begin_call ( void* event_thread, unsigned long event_id );

	void finish_call ( bool returned, unsigned long code, uint64_t at, uint64_t address, const wchar_t* note );

	void drop_call_return ( );

}