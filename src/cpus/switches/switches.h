#pragma once

#include "base/types/types.h"

namespace cpus {

	struct switch_case {

		const wchar_t* arch;
		const wchar_t* base;
		const char* bytes;
		uint32_t cases;

	};

	extern const switch_case switch_cases [ ];

	extern const int32_t switch_case_count;

	bool switch_found ( const switch_case& item, uint32_t& tables, uint32_t& cases );

	int32_t switches_self_test ( wchar_t* report, int32_t room );

}