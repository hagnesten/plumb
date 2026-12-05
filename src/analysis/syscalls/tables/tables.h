#pragma once

#include "base/types/types.h"

namespace analysis {

	struct syscall_name_row {

		int32_t number;
		const wchar_t* name;

	};

	extern const syscall_name_row darwin_calls [ ];
	extern const int32_t darwin_call_count;

	extern const syscall_name_row mach_traps [ ];
	extern const int32_t mach_trap_count;

	extern const syscall_name_row freebsd_calls [ ];
	extern const int32_t freebsd_call_count;

	extern const syscall_name_row bsd_common_calls [ ];
	extern const int32_t bsd_common_count;

	extern const syscall_name_row openbsd_calls [ ];
	extern const int32_t openbsd_call_count;

	extern const syscall_name_row netbsd_calls [ ];
	extern const int32_t netbsd_call_count;

	const wchar_t* syscall_lookup ( const syscall_name_row* rows, int32_t count, int64_t number );

}