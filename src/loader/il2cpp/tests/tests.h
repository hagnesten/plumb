#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void il2cpp_test_metadata ( crash_bytes& out, int32_t version );

	void il2cpp_test_image ( crash_bytes& out );

	int32_t il2cpp_self_test ( wchar_t* report, int32_t room );

}