#pragma once

#include "idc/jit/emit/emit.h"
#include "idc/values/values.h"

namespace idc {

	class engine;

	typedef int32_t ( IDC_JIT_ABI* native_entry ) ( engine* owner );

	struct jit_bridge {

		static int32_t IDC_JIT_ABI execute ( engine* owner, int32_t index );

		static int32_t IDC_JIT_ABI evaluate ( engine* owner, int32_t index );

		static int32_t IDC_JIT_ABI truth ( engine* owner, int32_t index, int32_t report );

		static int32_t IDC_JIT_ABI tick ( engine* owner, int32_t index );

		static value* IDC_JIT_ABI slots ( engine* owner );

	};

}