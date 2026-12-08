#pragma once

#include "assets/nm_graph/nm_graph.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr int32_t graph_field_list_limit = 48;

	struct graph_field {

		int32_t item = -1;
		base::text key;
		kv3_kind kind = kv3_kind::NONE;

	};

	void graph_field_text ( const kv3_tree& tree, int32_t item, base::writer& out );

	int32_t graph_node_fields ( const kv3_tree& tree, int32_t node, base::list < graph_field >& out );

	bool set_graph_field ( kv3_tree& tree, int32_t item, const wchar_t* value );

	bool set_graph_resource ( kv3_tree& tree, int32_t index, const wchar_t* path );

}