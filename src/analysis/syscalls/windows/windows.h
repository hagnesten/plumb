#pragma once

#include "loader/binary/binary.h"

namespace analysis {

	struct windows_entry {

		int32_t number = 0;
		int32_t name = 0;

	};

	struct windows_syscalls {

		base::list < windows_entry > entries;
		base::list < base::text > names;
		bool loaded = false;

	};

	int32_t windows_stub_number ( const loader::binary& library, uint64_t address );

	int32_t windows_collect ( const loader::binary& library, windows_syscalls& out );

	void windows_sort ( windows_syscalls& table );

	const windows_syscalls& windows_host_syscalls ( );

	const wchar_t* windows_syscall ( const windows_syscalls& table, int64_t number );

}