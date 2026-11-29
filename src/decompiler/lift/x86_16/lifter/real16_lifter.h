#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/lift/x86_16/machine/real16_machine.h"
#include "x86/instruction/instruction.h"
#include "base/list/list.h"

namespace decompiler {

	int32_t real16_callee_pops ( const analysis::database& db, uint64_t target );

	bool real16_touches_result ( const x86::instruction& ins, bool& reads, bool& writes );

	bool real16_result_used ( const base::list < x86::instruction >& list, int32_t at );

	int32_t real16_cleanup ( const base::list < x86::instruction >& list, int32_t at, int32_t& pops );

	bool real16_defines_result ( const x86::instruction& ins );

	int32_t real16_selector ( real16_machine& state, const x86::instruction& jump );

	void real16_spill_pushes ( real16_machine& state );

	void real16_parameters ( builder& b );

	void real16_plan_split ( const base::list < base::list < x86::instruction > >& listings, real16_machine& state );

}
