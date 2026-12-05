#pragma once

#include "analysis/syscalls/resolve/resolve.h"

namespace analysis {

	struct syscall_word_state {

		bool known = false;
		int64_t value = 0;
		int32_t age = 0;

	};

	bool syscall_read ( const loader::binary& file, uint64_t address, uint32_t width, bool big, uint32_t& out );

	void syscall_emit ( system os, loader::machine arch, abi_width width, uint64_t address, int64_t number, base::list < syscall_site >& out );

	bool arm_writes_r7 ( uint32_t word );

	bool thumb_writes_r7 ( uint32_t half );

	void scan_arm32_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	bool riscv_writes_a7 ( uint32_t word, bool compressed );

	void scan_riscv_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	bool mips_writes_v0 ( uint32_t word );

	void scan_mips_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	void scan_ppc_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	void scan_hexagon_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out );

	void scan_loongarch_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out );

}