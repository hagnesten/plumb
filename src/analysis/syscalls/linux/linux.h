#pragma once

#include "analysis/syscalls/tables/tables.h"

namespace analysis {

	extern const syscall_name_row linux_arm_calls [ ];
	extern const int32_t linux_arm_count;

	extern const syscall_name_row linux_riscv64_calls [ ];
	extern const int32_t linux_riscv64_count;

	extern const syscall_name_row linux_riscv32_calls [ ];
	extern const int32_t linux_riscv32_count;

	extern const syscall_name_row linux_mips_o32_calls [ ];
	extern const int32_t linux_mips_o32_count;

	extern const syscall_name_row linux_mips_n64_calls [ ];
	extern const int32_t linux_mips_n64_count;

	extern const syscall_name_row linux_mips_n32_calls [ ];
	extern const int32_t linux_mips_n32_count;

	extern const syscall_name_row linux_ppc32_calls [ ];
	extern const int32_t linux_ppc32_count;

	extern const syscall_name_row linux_ppc64_calls [ ];
	extern const int32_t linux_ppc64_count;

}