#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	bool trim_space ( const wchar_t*& text, int32_t& length );

	bool space_char ( wchar_t c );

}
