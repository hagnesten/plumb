#pragma once

#include "base/types/types.h"

namespace demangle::microsoft {

	bool is_mangled ( const char* mangled );

	bool demangle ( const char* mangled, wchar_t* out, int32_t room );

	bool short_name ( const char* mangled, wchar_t* out, int32_t room );

	int32_t bounded_length ( const char* text );

	bool run ( const char* mangled, wchar_t* out, int32_t room, bool brief );

	constexpr int32_t input_limit = 1 << 16;

}
