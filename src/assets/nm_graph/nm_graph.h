#pragma once

#include "assets/editable_doc/editable_doc.h"

namespace assets {

	constexpr int32_t nm_graph_depth_limit = 96;

	struct nm_graph_node {

		base::text kind;
		base::text path;
		int32_t item = -1;
		int32_t data_slot = -1;
		base::list < int32_t > links;

	};

	struct nm_graph {

		base::text skeleton;
		int32_t root = -1;
		base::list < base::text > parameters;
		base::list < base::text > parameter_kinds;
		base::list < base::text > resources;
		base::list < nm_graph_node > nodes;
		base::list < int32_t > referenced_nodes;
		base::list < int32_t > referenced_slots;
		kv3_tree tree;

	};

	struct nm_graph_values {

		base::list < base::text > text;
		base::list < double > numbers;
		const base::list < nm_graph >* referenced = nullptr;

	};

	bool load_nm_graph ( const uint8_t* data, uint64_t size, nm_graph& out );

	void default_graph_values ( const nm_graph& graph, nm_graph_values& out );

	int32_t evaluate_nm_graph ( const nm_graph& graph, const nm_graph_values& values, base::list < int32_t >& active );

	bool graph_condition ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth );

	double graph_number ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth );

	const wchar_t* graph_id ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth );

	int32_t graph_pose ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth, base::list < int32_t >& active );

	const wchar_t* graph_clip_path ( const nm_graph& graph, int32_t clip_node );

	const nm_graph* referenced_graph ( const nm_graph& graph, const nm_graph_values& values, int32_t node );

	void referenced_graph_values ( const nm_graph& parent, const nm_graph_values& values, const nm_graph& child, nm_graph_values& out );

	const wchar_t* graph_clip_path ( const nm_graph& graph, const nm_graph_values& values, int32_t clip_node );

}