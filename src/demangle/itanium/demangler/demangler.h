#pragma once

#include "base/types/types.h"
#include "demangle/common/common.h"

namespace demangle::itanium {

	bool is_mangled ( const char* mangled );

	bool demangle ( const char* mangled, wchar_t* out, int32_t room );

	bool short_name ( const char* mangled, wchar_t* out, int32_t room );

	int32_t bounded_length ( const char* text );

	bool has_prefix ( const char* text, int32_t length );

	bool render ( const char* text, int32_t length, output& into, bool brief );

	int32_t global_prefix ( const char* text, int32_t length, bool& constructor );

	bool run ( const char* mangled, wchar_t* out, int32_t room, bool brief );

	constexpr int32_t input_limit = 1 << 18;

}
