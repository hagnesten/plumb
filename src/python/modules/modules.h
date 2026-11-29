#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	extern const wchar_t* const plumb_functions [ ];

	extern const int32_t plumb_function_count;

	bool address_of ( const value& item, uint64_t& out );

}
