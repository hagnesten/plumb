#pragma once

#include "analysis/syscalls/resolve/resolve.h"

namespace analysis {

	void syscalls_test_file ( loader::binary& file, const uint8_t* bytes, uint32_t size, loader::machine arch, loader::format type );

	int32_t syscalls_scan_test ( const uint8_t* bytes, uint32_t size, loader::machine arch, bool big, abi_width width, base::list < syscall_site >& out );

	int32_t syscalls_self_test ( wchar_t* report, int32_t room );

}