#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	wchar_t lower_char ( wchar_t c );

	wchar_t upper_char ( wchar_t c );

	bool letter_char ( wchar_t c );

	bool digit_char ( wchar_t c );

	int32_t find_text_at ( const wchar_t* hay, int32_t hay_length, const wchar_t* needle, int32_t needle_length, int32_t start, int32_t end, bool backwards );

	void clamp_range ( int64_t length, int64_t& start, int64_t& end );

}
