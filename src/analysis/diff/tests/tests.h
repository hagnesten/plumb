#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"
#include "analysis/diff/features/features.h"

namespace analysis {

	void diff_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void make_shape ( function_shape& out, uint64_t exact, uint32_t instructions, uint32_t blocks, uint32_t calls, uint32_t seed );

	void link_call ( program_shape& program, int32_t caller, int32_t callee );

	int32_t diff_self_test ( wchar_t* report, int32_t room );

}
