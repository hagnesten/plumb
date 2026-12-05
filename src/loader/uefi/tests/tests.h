#pragma once

#include "loader/crash/testing/testing.h"

namespace loader {

	void uefi_test_pe ( crash_bytes& out );

	void uefi_test_te ( crash_bytes& out );

	void uefi_test_section ( crash_bytes& out, uint8_t type, const crash_bytes& body );

	void uefi_test_ui ( crash_bytes& out, const char* name );

	void uefi_test_volume ( crash_bytes& out );

	void uefi_test_uboot ( crash_bytes& out );

	void uefi_test_fdt ( crash_bytes& out );

	void uefi_test_lzma ( crash_report& report );

	void uefi_test_images ( crash_report& report );

	void uefi_test_boot ( crash_report& report );

	int32_t uefi_self_test ( wchar_t* report, int32_t room );

}