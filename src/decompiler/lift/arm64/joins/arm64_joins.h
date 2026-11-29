#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "decompiler/builder/builder.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	bool a64_flag_writer ( a64 kind );

	bool a64_flag_clobber ( a64 kind );

	bool a64_flag_neutral ( a64 kind );

	bool a64_flag_reader ( a64 kind );

	int32_t a64_reader_condition ( const arm64::instruction& ins );

	bool a64_flags_ready ( const builder& b, const base::list < base::list < a64 > >& kinds, const base::list < int32_t >& joined, int32_t block, int32_t depth );

	void arm64_flag_joins ( builder& b, const base::list < base::list < arm64::instruction > >& listings, const base::list < base::list < a64 > >& kinds, base::list < int32_t >& joined, base::list < int32_t >& set_joined, base::list < int32_t >& set_cond );

}
