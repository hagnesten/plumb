#pragma once

#include "base/types/types.h"

namespace debugger::trace {

	enum class signal_action : uint8_t {

		BREAK,
		PASS,
		SWALLOW,

	};

	bool ends_program ( int32_t number );

	bool program_catches ( int32_t process, int32_t number );

	signal_action action_for ( int32_t number );

	int32_t deliverable ( int32_t number );

}