#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"

namespace debugger {

	void confirm ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void test_unwind ( gauge::test_tally& tally );

	void test_taps ( gauge::test_tally& tally );

	void test_logs ( gauge::test_tally& tally );

	void test_faults ( gauge::test_tally& tally );

	int32_t self_test ( wchar_t* report, int32_t room );

}