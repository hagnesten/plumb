#pragma once

#include "base/types/types.h"
#include "debugger/control/session/session.h"

namespace debugger {

	struct fault_name {

		uint32_t code;
		const wchar_t* name;
		fault_mode mode;

	};

	constexpr int32_t fault_name_count = 16;

	extern const fault_name fault_names [ fault_name_count ];

	extern const wchar_t* const fault_mode_names [ 4 ];

	extern const bool fault_codes_are_signals;

	const wchar_t* fault_label ( uint32_t code );

	fault_mode default_mode ( uint32_t code );

	fault_mode rule_for ( uint32_t code );

}