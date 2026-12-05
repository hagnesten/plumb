#pragma once

#include "base/types/types.h"

namespace demangle::swift {

	bool is_mangled ( const char* mangled );

	bool demangle ( const char* mangled, wchar_t* out, int32_t room );

	bool short_name ( const char* mangled, wchar_t* out, int32_t room );

	bool run ( const char* mangled, wchar_t* out, int32_t room, bool brief );

	constexpr int32_t input_limit = 1 << 13;

}