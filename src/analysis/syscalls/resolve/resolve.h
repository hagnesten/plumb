#pragma once

#include "analysis/database/database.h"

namespace analysis {

	enum class system : uint8_t {

		unknown,
		linux,
		freebsd,
		openbsd,
		netbsd,
		darwin,
		windows

	};

	enum class abi_width : uint8_t {

		narrow,
		n32,
		wide

	};

	struct syscall_site {

		uint64_t address = 0;
		int64_t number = 0;
		system os = system::unknown;
		bool mach = false;
		const wchar_t* name = nullptr;

	};

	struct syscall_tracker {

		bool known [ 32 ] = { };
		int64_t value [ 32 ] = { };

	};

	system note_system ( const loader::binary& file );

	system binary_system ( const loader::binary& file );

	const wchar_t* system_label ( system os );

	abi_width binary_width ( const loader::binary& file );

	const wchar_t* syscall_name ( system os, loader::machine arch, int64_t number, bool& mach, abi_width width = abi_width::wide );

	const wchar_t* linux_syscall_name ( loader::machine arch, int64_t number, abi_width width );

	void describe_syscall ( const syscall_site& site, base::writer& out );

	void scan_x86_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	void scan_arm64_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	int32_t find_syscalls ( const database& db, base::list < syscall_site >& out );

}