#pragma once

#include "plugins/particles/core/core.h"
#include "plugins/shared/mcp_args/mcp_args.h"

namespace particles {

	constexpr int32_t particle_mcp_count = 24;

	constexpr int32_t particle_mcp_list_limit = 400;

	extern const plugin::mcp_tool_info particle_mcp_tools [ particle_mcp_count ];

	using mcp_args::mcp_output;

	using mcp_args::mcp_text;

	using mcp_args::mcp_number;

	int32_t module_item ( const assets::kv3_tree& tree, int32_t number );

	int32_t field_path ( assets::kv3_tree& tree, int32_t from, const wchar_t* path, const wchar_t* value, bool create );

}