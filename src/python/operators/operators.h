#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	int32_t dunder_for ( op mark );

	int32_t reflected_for ( op mark );

	const wchar_t* operator_text ( op mark );

	int64_t range_length ( int64_t start, int64_t stop, int64_t step );

	bool text_equal ( const str_object* a, const str_object* b );

}
