#pragma once

#include "plugins/models/core/core.h"
#include "base/writer/writer.h"

namespace models {

	constexpr float graph_node_width = 168.0f;

	constexpr float graph_node_height = 44.0f;

	constexpr float graph_node_gap = 22.0f;

	void short_node_kind ( const wchar_t* kind, base::writer& out );

}