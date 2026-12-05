#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"
#include "typelib/targets/targets.h"

namespace decompiler {

	struct bank_cross_case {

		typelib::target_kind kind;
		const wchar_t* label;
		int32_t size_offset;

	};

	void test_bank_cross ( gauge::test_tally& tally );

	void bank_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void test_bank_windows ( gauge::test_tally& tally );

	void test_bank_linux ( gauge::test_tally& tally );

	void test_bank_coverage ( gauge::test_tally& tally );

	void test_bank_driver ( gauge::test_tally& tally );

	void test_bank_macos ( gauge::test_tally& tally );

	int32_t bank_self_test ( wchar_t* report, int32_t room );

}