#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void unreal_test_memory ( crash_bytes& out );

	void unreal_test_sections ( binary& file, crash_bytes& memory );

	int32_t unreal_self_test ( wchar_t* report, int32_t room );

}