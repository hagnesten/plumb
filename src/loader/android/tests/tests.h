#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	struct android_attribute {

		uint32_t name = 0;
		uint32_t raw = 0;
		uint8_t type = 0;
		uint32_t data = 0;

	};

	void android_uleb ( crash_bytes& out, uint32_t value );

	void android_manifest ( crash_bytes& out, bool utf8 );

	void android_dex ( crash_bytes& out );

	void android_oat ( crash_bytes& out, bool counted );

	void android_vdex ( crash_bytes& out, const crash_bytes& dex );

	void android_test_manifest ( crash_report& report );

	void android_test_oat ( crash_report& report );

	void android_test_containers ( crash_report& report );

	int32_t android_self_test ( wchar_t* report, int32_t room );

}