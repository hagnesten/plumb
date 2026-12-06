#pragma once

#include "base/types/types.h"
#include "base/text/text.h"

namespace debugger {

	constexpr int32_t format_register_count = 4;

	bool trace_from_prototype ( const wchar_t* prototype, base::text& name, base::text& arguments, base::text& result );

	const wchar_t* argument_register ( int32_t index );

	bool is_pointer_type ( const wchar_t* text, int32_t length );

	bool is_float_type ( const wchar_t* text, int32_t length );

	bool is_void_type ( const wchar_t* text, int32_t length );

}