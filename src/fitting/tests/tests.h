#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"

namespace fitting {

	void expect ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void test_layout ( gauge::test_tally& tally );

	void test_values ( gauge::test_tally& tally );

	void test_address ( gauge::test_tally& tally );

	void test_guess ( gauge::test_tally& tally );

	void test_export ( gauge::test_tally& tally );

	void test_lines ( gauge::test_tally& tally );

	void test_snapshots ( gauge::test_tally& tally );

	int32_t self_test ( wchar_t* report, int32_t room );

}