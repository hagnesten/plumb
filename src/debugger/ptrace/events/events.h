#pragma once

#include "debugger/control/session/session.h"
#include "x86/instruction/instruction.h"
#include "base/list/list.h"

namespace debugger::trace {

	enum class step_result : int32_t {

		STEPPED,
		FAULTED,
		INTERRUPTED,
		GONE,

	};

	void on_stop ( int32_t id, int32_t status, bool hold );

	void stop_all ( );

	void resume_all ( );

	void continue_thread ( int32_t id );

	step_result step_once ( int32_t id );

	void pause_at ( int32_t id, const wchar_t* note );

	void obey ( order value );

	void kill_target ( );

	void detach_target ( );

	uint32_t worker_main ( void* argument );

	bool fatal ( int32_t number );

	void signal_note ( int32_t number, wchar_t* out );

	uint64_t pc_of ( int32_t id );

	void set_pc ( int32_t id, uint64_t value );

	int32_t take_order ( );

	int32_t peek_order ( );

	void note_child ( int32_t id, bool shared_memory );

	void child_stopped ( int32_t id );

	void thread_gone ( int32_t id, int32_t status );

	void event_stop ( int32_t id, int32_t event );

	void rewind_trap ( int32_t id );

	bool decode_here ( int32_t id, uint64_t& pc, x86::instruction& out );

	int32_t focus_thread ( );

	void finish_step ( int32_t id, step_result result, const wchar_t* note );

	bool landed_on_point ( int32_t id );

	void continue_like ( int32_t id );

	void continue_step_out ( int32_t id );

	void on_trap ( int32_t id );

	void split_arguments ( const char* text, base::list < char >& storage, base::list < int32_t >& starts );

	bool begin_launch ( );

	int32_t attach_threads ( );

	bool begin_attach ( );

}
