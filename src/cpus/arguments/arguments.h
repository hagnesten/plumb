#pragma once

#include "isa/convention/convention.h"
#include "isa/testing/testing.h"

namespace cpus {

	struct argument_case {

		const isa::description* cpu;
		const isa::calling_convention* convention;
		const char* lines [ 4 ];
		int32_t expected;

	};

	int32_t build_lines ( const isa::description& cpu, const char* const* lines, int32_t count, uint8_t* out, int32_t room );

	int32_t arguments_self_test ( wchar_t* report, int32_t room );

}