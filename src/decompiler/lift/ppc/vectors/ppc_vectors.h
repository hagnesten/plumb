#pragma once

#include "base/types/types.h"

namespace decompiler {

	constexpr int32_t ppc_intrinsic_base = 41000;

	constexpr int32_t ppc_intrinsic_slots = 1024;

	extern wchar_t ppc_intrinsic_names [ ppc_intrinsic_slots ] [ 24 ];

	int32_t ppc_intrinsic ( const char* mnemonic );

	const wchar_t* ppc_intrinsic_name ( int32_t id );

	bool ppc_intrinsic_id ( int32_t id );

}
