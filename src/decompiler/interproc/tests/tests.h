#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"
#include "decompiler/output/output.h"

namespace decompiler {

	void interproc_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void add_result_line ( result& code, const wchar_t* text );

	int32_t interproc_self_test ( wchar_t* report, int32_t room );

}
