#pragma once

#include "isa/roundtrip/roundtrip.h"

namespace cpus {

	struct assembly_target {

		const isa::description* cpu;
		const wchar_t* label;

	};

	int32_t assembly_targets ( assembly_target* out, int32_t room );

	int32_t assembly_self_test ( wchar_t* report, int32_t room );

}