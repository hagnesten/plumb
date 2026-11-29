#pragma once

#include "base/list/list.h"
#include "x86/instruction/instruction.h"

namespace debugger::remote {

	int32_t take_order ( );

	int32_t peek_order ( );

	bool resume_raw ( char kind );

	bool step_raw ( base::list < char >& reply );

	bool continue_raw ( base::list < char >& reply );

	bool temporary_run ( uint64_t address, const wchar_t* note, base::list < char >& reply );

	bool decode_at ( uint64_t pc, x86::instruction& ins );

	void step_out ( base::list < char >& reply );

	void kill_target ( );

	void obey ( int32_t value );

}
