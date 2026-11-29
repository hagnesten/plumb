#pragma once

#include "base/types/types.h"

namespace base {

	int32_t utf8_from_wide ( const wchar_t* text, int32_t length, char* out, int32_t room );

	int32_t wide_from_utf8 ( const char* text, int32_t length, wchar_t* out, int32_t room );

}
