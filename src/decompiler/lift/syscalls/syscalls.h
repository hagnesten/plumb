#pragma once

#include "base/types/types.h"

namespace decompiler {

	struct syscall_entry {

		const wchar_t* name;
		uint8_t count;

	};

	struct syscall_row {

		int32_t number;
		syscall_entry entry;

	};

	extern const syscall_row syscalls64 [ ];

	extern const int32_t syscalls64_count;

	extern const syscall_row syscalls32 [ ];

	extern const int32_t syscalls32_count;

	constexpr int32_t syscall_base = 3000;

	constexpr int32_t syscall32_base = 4000;

	constexpr int32_t syscall_limit = 600;

	constexpr int32_t arm64_syscall_base = 5000;

	extern const syscall_row syscalls_arm64 [ ];

	extern const int32_t syscalls_arm64_count;

	const syscall_entry* linux_syscall ( int64_t number, bool wide );

	const syscall_entry* arm64_syscall ( int64_t number );

	const wchar_t* syscall_intrinsic_name ( int32_t id );

	const wchar_t* arm64_syscall_name ( int32_t id );

}
