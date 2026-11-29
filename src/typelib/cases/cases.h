#pragma once

#include "base/types/types.h"
#include "typelib/targets/targets.h"

namespace typelib {

	enum class check_kind : uint8_t {

		SIZE,
		ALIGN,
		OFFSET,
		BIT,
		CONSTANT,
		PARAMS,
		ERRORS,
		VARIADIC,
		CONVENTION,

	};

	struct layout_case {

		const char* label;
		target_kind target;
		check_kind check;
		const char* prelude;
		const char* source;
		const char* subject;
		const char* member;
		int64_t expected;

	};

	struct header_check {

		const char* type;
		const char* member;
		int64_t expected;

	};

	extern const char windows_types_source [ ];

	extern const char context_source [ ];

	extern const char linux_types_source [ ];

	extern const layout_case layout_cases [ ];

	extern const int32_t layout_case_count;

	extern const header_check windows_header_checks [ ];

	extern const int32_t windows_header_check_count;

	extern const header_check windows_x86_header_checks [ ];

	extern const int32_t windows_x86_header_check_count;

	extern const header_check linux_header_checks [ ];

	extern const int32_t linux_header_check_count;

	extern const char* const linux_stress_headers [ ];

	extern const int32_t linux_stress_header_count;

}
