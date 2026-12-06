#pragma once

#include "debugger/control/session/session.h"
#include "debugger/ptrace/vectors/vectors.h"
#include "debugger/target/modules/modules.h"
#include "debugger/traps/breakpoints/breakpoints.h"
#include "debugger/traps/conditions/conditions.h"
#include "debugger/traps/coverage/coverage.h"
#include "debugger/traps/hardware/hardware.h"
#include "platform/threads/threads.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace debugger::trace {

	struct thread_state {

		int32_t id = 0;
		bool stopped = false;
		bool stop_sent = false;
		bool fresh = false;
		int32_t expected_stops = 0;
		int32_t pending_signal = 0;
		bool in_syscall = false;
		long syscall_number = -1;
		uint64_t syscall_args [ 6 ] = { };

	};

	struct fork_child {

		int32_t id = 0;
		bool shared_memory = false;
		bool known = false;
		bool stopped = false;

	};

	struct bridge_state {

		platform::lock guard;
		snapshot published;
		volatile int32_t pending = 0;
		volatile int32_t wanted_serial = 0;
		volatile int32_t hardware_serial = 0;
		volatile int32_t cover_serial = 0;
		base::list < uint64_t > wanted;
		base::list < condition_entry > conditions;
		base::list < uint64_t > cover_wanted;
		base::list < uint64_t > cover_hits;
		base::list < module_info > loaded;
		base::list < base::text > messages;
		base::list < register_change > changes;
		base::list < exception_rule > rules;
		hardware_point hardware_wanted [ 4 ];
		uint64_t run_target = 0;
		int64_t trace_wanted = 0;
		wchar_t trace_path [ 600 ] = { };
		volatile int64_t memory = -1;
		void* worker = nullptr;

	};

	struct inferior_state {

		wchar_t path [ 600 ] = { };
		wchar_t arguments [ 1000 ] = { };
		wchar_t module [ 260 ] = { };
		int32_t attach_id = 0;
		uint64_t entry = 0;
		bool wide = true;
		int32_t process = 0;
		bool alive = false;
		bool paused = false;
		bool entry_reached = false;
		bool stepping_out = false;
		bool killing = false;
		uint64_t image_base = 0;
		int32_t focus = 0;
		int32_t synced_serial = -1;
		int32_t hardware_synced = -1;
		int32_t cover_synced = -1;
		uint64_t synced_base = 0;
		uint64_t hardware_base = 0;
		uint64_t modules_checked = 0;
		base::list < thread_state > threads;
		base::list < fork_child > children;
		base::list < breakpoint > points;
		base::list < cover_point > cover;
		hardware_point hardware [ 4 ];

	};

	extern bridge_state bridge;

	extern inferior_state inferior;

	thread_state* find_thread ( int32_t id );

	thread_state& add_thread ( int32_t id, bool stopped );

	void remove_thread ( int32_t id );

	fork_child* find_child ( int32_t id );

	void remove_child ( int32_t id );

	void log_line ( const wchar_t* text );

	void publish ( status state, int32_t thread, const wchar_t* note );

	void finish ( const wchar_t* note );

	uint64_t hex_field ( const char*& at );

	void skip_field ( const char*& at );

	void refresh_modules ( );

	uint64_t runtime_base ( );

}