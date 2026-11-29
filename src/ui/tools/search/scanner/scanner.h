#pragma once

#include "ui/core/app/app.h"

namespace ui {

	extern const wchar_t* const scan_kind_labels [ 7 ];

	extern const int32_t scan_kind_sizes [ 7 ];

	extern const int32_t scan_kind_steps [ 7 ];

	extern const wchar_t* const scan_rule_labels [ 5 ];

	constexpr int32_t scan_hit_limit = 2000000;

	constexpr uint64_t scan_byte_budget = 1ull << 31;

	double scan_as_real ( int32_t kind, uint64_t bits );

	int64_t scan_as_signed ( int32_t kind, uint64_t bits );

}
