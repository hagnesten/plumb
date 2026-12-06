#pragma once

#include "base/types/types.h"

namespace host {

	bool call_test_mode ( );

	int32_t trace_value_after ( const wchar_t* line, const wchar_t* marker, int32_t fallback );

}