#pragma once

#include "plugins/materials/core/core.h"
#include "plugins/shared/mcp_args/mcp_args.h"

namespace materials {

	constexpr int32_t material_mcp_count = 14;

	constexpr int32_t material_mcp_list_limit = 400;

	extern const plugin::mcp_tool_info material_mcp_tools [ material_mcp_count ];

}