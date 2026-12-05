#pragma once

#include "base/types/types.h"
#include "gauge/tests/tests.h"

namespace procinfo {

	void verify ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	void test_images ( gauge::test_tally& tally );

	void test_resources ( gauge::test_tally& tally );

	void test_self ( gauge::test_tally& tally );

	int32_t self_test ( wchar_t* report, int32_t room );

}
