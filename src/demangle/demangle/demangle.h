#pragma once

#include "base/types/types.h"

namespace demangle {

	enum class scheme : uint8_t {

		none,
		itanium,
		microsoft,
		rust,
		swift

	};

	scheme detect ( const char* mangled );

	bool demangle ( const char* mangled, wchar_t* out, int32_t room );

	bool short_name ( const char* mangled, wchar_t* out, int32_t room );
	bool display_name ( const char* mangled, wchar_t* out, int32_t room );

}