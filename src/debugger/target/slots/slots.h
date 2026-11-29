#pragma once

#include "base/types/types.h"

namespace debugger {

	int32_t register_slot ( const wchar_t* name, bool wide );

	int32_t stack_slot ( bool wide );

	int32_t program_slot ( bool wide );

	extern const wchar_t* const gdb_names64 [ 18 ];

	extern const wchar_t* const gdb_names32 [ 10 ];

}
