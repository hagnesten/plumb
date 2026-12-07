#pragma once

#include "plugins/models/core/core.h"
#include "plugins/shared/mcp_args/mcp_args.h"

namespace models {

	constexpr int32_t model_mcp_count = 14;

	constexpr int32_t model_mcp_list_limit = 400;

	constexpr int32_t model_field_line_limit = 600;

	constexpr int32_t model_kind_count = 12;

	extern const plugin::mcp_tool_info model_mcp_tools [ model_mcp_count ];

	extern const wchar_t* const model_kind_names [ model_kind_count ];

	void list_model_fields ( const assets::kv3_tree& tree, int32_t node, mcp_args::mcp_output& text, int32_t limit );

}