#pragma once

#include "plugins/api/api.h"
#include "base/list/list.h"

namespace mcp_args {

	struct mcp_output {

		base::list < wchar_t > chars;

		mcp_output& add ( const wchar_t* value );

		mcp_output& add ( wchar_t value );

		mcp_output& number ( int64_t value );

		mcp_output& fixed ( double value, int32_t decimals );

		const wchar_t* text ( );

	};

	const wchar_t* mcp_text ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key );

	double mcp_number ( const plugin::mcp_argument* args, int32_t count, const wchar_t* key, double fallback );

}