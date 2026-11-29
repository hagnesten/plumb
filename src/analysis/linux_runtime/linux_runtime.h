#pragma once

#include "analysis/runtime_names/runtime_names.h"

namespace analysis {

	extern const runtime_entry linux_runtime_table [ ];

	extern const int32_t linux_runtime_count;

	const wchar_t* linux_runtime_name ( uint64_t key );

}
