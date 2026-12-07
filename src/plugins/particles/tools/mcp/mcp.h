#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t particle_mcp_count = 24;

	constexpr int32_t particle_mcp_list_limit = 400;

	extern const plugin::mcp_tool_info particle_mcp_tools [ particle_mcp_count ];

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

	int32_t module_item ( const assets::kv3_tree& tree, int32_t number );

	int32_t field_path ( assets::kv3_tree& tree, int32_t from, const wchar_t* path, const wchar_t* value, bool create );

}