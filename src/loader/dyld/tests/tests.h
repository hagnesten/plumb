#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void dyld_test_cache ( crash_bytes& out );

	int32_t dyld_self_test ( wchar_t* report, int32_t room );

}