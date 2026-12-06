#pragma once

#include "debugger/control/session/session.h"

namespace debugger {

	int32_t register_slot ( const wchar_t* name, bool wide );

	int32_t stack_slot ( bool wide );

	int32_t program_slot ( bool wide );

	extern const wchar_t* const gdb_names64 [ 18 ];

	extern const wchar_t* const gdb_names32 [ 10 ];

	extern const wchar_t* const arm64_register_names [ 34 ];

	extern const wchar_t* const arm_register_names [ 17 ];

	extern const wchar_t* const riscv_register_names [ 33 ];

	extern const wchar_t* const mips_register_names [ 38 ];

	extern const wchar_t* const ppc_register_names [ 38 ];

	int32_t set_register_rows ( register_set set, bool wide );

	int32_t set_register_index ( register_set set, bool wide, int32_t row );

	const wchar_t* set_register_name ( register_set set, bool wide, int32_t slot );

	int32_t set_register_find ( register_set set, bool wide, const wchar_t* name );

	int32_t set_stack_slot ( register_set set, bool wide );

	int32_t set_program_slot ( register_set set, bool wide );

	int32_t snapshot_rows ( const snapshot& value );

	int32_t snapshot_index ( const snapshot& value, int32_t row );

	const wchar_t* snapshot_register_name ( const snapshot& value, int32_t slot );

	int32_t snapshot_register_find ( const snapshot& value, const wchar_t* name );

}