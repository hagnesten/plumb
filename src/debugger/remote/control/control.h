#pragma once

#include "base/list/list.h"

namespace debugger::remote {

	enum class step_kind : uint8_t {

		OTHER,
		CALL,
		RETURN,

	};

	struct step_shape {

		step_kind kind = step_kind::OTHER;
		uint64_t after = 0;
		int32_t length = 0;

	};

	int32_t take_order ( );

	int32_t peek_order ( );

	bool resume_raw ( char kind );

	bool step_raw ( base::list < char >& reply );

	bool continue_raw ( base::list < char >& reply );

	bool temporary_run ( uint64_t address, const wchar_t* note, base::list < char >& reply );

	bool thumb_now ( );

	bool classify_at ( uint64_t pc, step_shape& out );

	int32_t breakpoint_kind ( uint64_t address );

	void step_out ( base::list < char >& reply );

	void kill_target ( );

	void obey ( int32_t value );

}
