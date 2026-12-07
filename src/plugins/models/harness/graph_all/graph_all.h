#pragma once

#include "plugins/api/api.h"
#include "assets/nm_graph/nm_graph.h"

namespace harness {

	void graph_ids ( const assets::nm_graph& graph, base::list < base::text >& out );

	bool model_graph_all_mode ( plugin::host& owner );

}