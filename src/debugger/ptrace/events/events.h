#pragma once

#include "debugger/control/session/session.h"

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

}
