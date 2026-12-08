#pragma once

#include "plugins/models/core/core.h"
#include "assets/nm_graph_edit/nm_graph_edit.h"

namespace models {

	constexpr int32_t graph_node_field_rows = 12;

	assets::kv3_tree* graph_doc_tree ( assets::editable_doc& doc );

}