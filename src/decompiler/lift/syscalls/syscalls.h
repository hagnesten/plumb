#pragma once

#include "base/types/types.h"
#include "analysis/syscalls/tables/tables.h"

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

	constexpr int32_t table_syscall_base = 50000;

	constexpr int32_t table_syscall_span = 2000;

	constexpr int32_t table_syscall_tables = 7;

	const analysis::syscall_name_row* syscall_table ( int32_t which, int32_t& count );

	int32_t table_syscall_id ( int32_t which, int64_t number, int32_t& args );

	const wchar_t* table_syscall_name ( int32_t id );

}