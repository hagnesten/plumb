#include "assets/nm_graph/nm_graph.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool assets::load_nm_graph ( const uint8_t* data, uint64_t size, nm_graph& out ) {

	out = nm_graph ( );

	editable_doc doc;

	if ( !load_editable_doc ( data, size, doc ) )
		return false;

	int32_t block = editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	out.tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;

	const kv3_tree& tree = out.tree;
	int32_t root = tree.root;
	const wchar_t* skeleton = tree_string ( tree, root, L"m_skeleton" );
	int32_t parameters = tree_child ( tree, root, L"m_controlParameterIDs" );
	int32_t resources = tree_child ( tree, root, L"m_resources" );
	int32_t nodes = tree_child ( tree, root, L"m_nodes" );
	int32_t paths = tree_child ( tree, root, L"m_nodePaths" );

	out.skeleton.set ( skeleton ? skeleton : L"" );
	out.root = static_cast < int32_t > ( tree_number ( tree, root, L"m_nRootNodeIdx", -1.0 ) );

	for ( int32_t k = 0; parameters >= 0 && k < tree.items [ static_cast < size_t > ( parameters ) ].children.count ( ); k++ )
		out.parameters.push ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( parameters ) ].children [ static_cast < size_t > ( k ) ] ) ].text );

	for ( int32_t k = 0; resources >= 0 && k < tree.items [ static_cast < size_t > ( resources ) ].children.count ( ); k++ )
		out.resources.push ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( resources ) ].children [ static_cast < size_t > ( k ) ] ) ].text );

	if ( nodes < 0 )
		return false;

	for ( int32_t k = 0; k < tree.items [ static_cast < size_t > ( nodes ) ].children.count ( ); k++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( nodes ) ].children [ static_cast < size_t > ( k ) ];
		nm_graph_node& made = out.nodes.emplace ( );
		const wchar_t* kind = tree_string ( tree, item, L"_class" );
		base::writer short_kind;

		for ( const wchar_t* at = kind ? kind : L""; *at && *at != L':'; at++ )
			short_kind.add ( *at );

		made.kind = base::text ( short_kind.text ( ) );
		made.item = item;
		made.data_slot = static_cast < int32_t > ( tree_number ( tree, item, L"m_nDataSlotIdx", -1.0 ) );

		if ( paths >= 0 && k < tree.items [ static_cast < size_t > ( paths ) ].children.count ( ) )
			made.path = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( paths ) ].children [ static_cast < size_t > ( k ) ] ) ].text;

		base::list < int32_t > stack;

		stack.push ( item );

		while ( !stack.empty ( ) ) {

			int32_t at = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];
			const kv3_item& node = tree.items [ static_cast < size_t > ( at ) ];

			stack.pop ( );

			for ( int32_t child : node.children )
				stack.push ( child );

			if ( at == item || !node.keyed || base::same_text ( node.key.get ( ), L"m_nNodeIdx" ) )
				continue;

			const wchar_t* key = node.key.get ( );
			bool single = node.kind == kv3_kind::INTEGER && base::ends_with_folded ( key, L"NodeIdx" );
			bool many = node.kind == kv3_kind::ARRAY && base::ends_with_folded ( key, L"NodeIndices" );

			if ( single && node.integer >= 0 )
				made.links.push ( static_cast < int32_t > ( node.integer ) );

			for ( int32_t c = 0; many && c < node.children.count ( ); c++ ) {

				int64_t value = tree.items [ static_cast < size_t > ( node.children [ static_cast < size_t > ( c ) ] ) ].integer;

				if ( value >= 0 )
					made.links.push ( static_cast < int32_t > ( value ) );

			}

		}

	}

	for ( int32_t k = 0; k < out.parameters.count ( ); k++ )
		out.parameter_kinds.push ( k < out.nodes.count ( ) ? out.nodes [ static_cast < size_t > ( k ) ].kind : base::text ( L"" ) );

	int32_t slots = tree_child ( tree, root, L"m_referencedGraphSlots" );

	for ( int32_t k = 0; slots >= 0 && k < tree.items [ static_cast < size_t > ( slots ) ].children.count ( ); k++ ) {

		int32_t slot = tree.items [ static_cast < size_t > ( slots ) ].children [ static_cast < size_t > ( k ) ];

		out.referenced_nodes.push ( static_cast < int32_t > ( tree_number ( tree, slot, L"m_nNodeIdx", -1.0 ) ) );
		out.referenced_slots.push ( static_cast < int32_t > ( tree_number ( tree, slot, L"m_dataSlotIdx", -1.0 ) ) );

	}

	return out.root >= 0 && out.root < out.nodes.count ( );

}

void assets::default_graph_values ( const nm_graph& graph, nm_graph_values& out ) {

	out.text.clear ( );
	out.numbers.clear ( );

	for ( int32_t k = 0; k < graph.parameters.count ( ); k++ ) {

		out.text.push ( base::text ( L"" ) );
		out.numbers.push ( 0.0 );

	}

}

const wchar_t* assets::graph_id ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth ) {

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > nm_graph_depth_limit )
		return L"";

	if ( node < values.text.count ( ) && base::contains_folded ( graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ), L"ControlParameterID" ) )
		return values.text [ static_cast < size_t > ( node ) ].get ( ) ? values.text [ static_cast < size_t > ( node ) ].get ( ) : L"";

	int32_t input = static_cast < int32_t > ( tree_number ( graph.tree, graph.nodes [ static_cast < size_t > ( node ) ].item, L"m_nInputValueNodeIdx", -1.0 ) );

	return input >= 0 ? graph_id ( graph, values, input, depth + 1 ) : L"";

}

double assets::graph_number ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth ) {

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > nm_graph_depth_limit )
		return 0.0;

	const nm_graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
	const kv3_tree& tree = graph.tree;
	const wchar_t* kind = item.kind.get ( );

	if ( node < values.numbers.count ( ) && ( base::contains_folded ( kind, L"ControlParameterFloat" ) || base::contains_folded ( kind, L"ControlParameterInt" ) ) )
		return values.numbers [ static_cast < size_t > ( node ) ];

	if ( node < values.numbers.count ( ) && base::contains_folded ( kind, L"ControlParameterBool" ) )
		return values.numbers [ static_cast < size_t > ( node ) ] != 0.0 ? 1.0 : 0.0;

	if ( base::same_text ( kind, L"CNmIDToFloatNode" ) ) {

		const wchar_t* id = graph_id ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nInputValueNodeIdx", -1.0 ) ), depth + 1 );
		int32_t ids = tree_child ( tree, item.item, L"m_IDs" );
		int32_t numbers = tree_child ( tree, item.item, L"m_values" );

		for ( int32_t k = 0; ids >= 0 && numbers >= 0 && k < tree.items [ static_cast < size_t > ( ids ) ].children.count ( ) && k < tree.items [ static_cast < size_t > ( numbers ) ].children.count ( ); k++ )
			if ( base::same_text ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( ids ) ].children [ static_cast < size_t > ( k ) ] ) ].text.get ( ), id ) )
				return tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( numbers ) ].children [ static_cast < size_t > ( k ) ] ) ].real;

		return tree_number ( tree, item.item, L"m_defaultValue", 0.0 );

	}

	if ( base::same_text ( kind, L"CNmFloatSwitchNode" ) ) {

		bool flag = graph_condition ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nSwitchValueNodeIdx", -1.0 ) ), depth + 1 );
		int32_t chosen = static_cast < int32_t > ( tree_number ( tree, item.item, flag ? L"m_nTrueValueNodeIdx" : L"m_nFalseValueNodeIdx", -1.0 ) );

		return chosen >= 0 ? graph_number ( graph, values, chosen, depth + 1 ) : tree_number ( tree, item.item, flag ? L"m_flTrueValue" : L"m_flFalseValue", 0.0 );

	}

	int32_t input = static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nInputValueNodeIdx", -1.0 ) );

	return input >= 0 ? graph_number ( graph, values, input, depth + 1 ) : 0.0;

}

bool assets::graph_condition ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth ) {

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > nm_graph_depth_limit )
		return false;

	const nm_graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
	const kv3_tree& tree = graph.tree;
	const wchar_t* kind = item.kind.get ( );

	if ( node < values.numbers.count ( ) && base::contains_folded ( kind, L"ControlParameterBool" ) )
		return values.numbers [ static_cast < size_t > ( node ) ] != 0.0;

	if ( base::same_text ( kind, L"CNmNotNode" ) )
		return !graph_condition ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nInputValueNodeIdx", -1.0 ) ), depth + 1 );

	if ( base::same_text ( kind, L"CNmAndNode" ) || base::same_text ( kind, L"CNmOrNode" ) ) {

		bool all = base::same_text ( kind, L"CNmAndNode" );
		int32_t list = tree_child ( tree, item.item, L"m_conditionNodeIndices" );
		bool result = all;

		for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			bool part = graph_condition ( graph, values, static_cast < int32_t > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ].integer ), depth + 1 );

			result = all ? result && part : result || part;

		}

		return result;

	}

	if ( base::same_text ( kind, L"CNmIDComparisonNode" ) ) {

		const wchar_t* id = graph_id ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nInputValueNodeIdx", -1.0 ) ), depth + 1 );
		int32_t ids = tree_child ( tree, item.item, L"m_comparisionIDs" );
		bool found = false;

		for ( int32_t k = 0; ids >= 0 && k < tree.items [ static_cast < size_t > ( ids ) ].children.count ( ); k++ )
			found = found || base::same_text ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( ids ) ].children [ static_cast < size_t > ( k ) ] ) ].text.get ( ), id );

		const wchar_t* comparison = tree_string ( tree, item.item, L"m_comparison" );

		return comparison && base::contains_folded ( comparison, L"Not" ) ? !found : found;

	}

	return false;

}

int32_t assets::graph_pose ( const nm_graph& graph, const nm_graph_values& values, int32_t node, int32_t depth, base::list < int32_t >& active ) {

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > nm_graph_depth_limit )
		return -1;

	const nm_graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
	const kv3_tree& tree = graph.tree;
	const wchar_t* kind = item.kind.get ( );

	active.push ( node );

	if ( base::same_text ( kind, L"CNmClipNode" ) )
		return node;

	auto follow = [ & ] ( const wchar_t* key ) {

		return graph_pose ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, key, -1.0 ) ), depth + 1, active );

	};

	auto option = [ & ] ( const wchar_t* list_key, int32_t pick ) {

		int32_t list = tree_child ( tree, item.item, list_key );

		if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].children.empty ( ) )
			return -1;

		pick = base::clamp ( pick, 0, tree.items [ static_cast < size_t > ( list ) ].children.count ( ) - 1 );

		return graph_pose ( graph, values, static_cast < int32_t > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( pick ) ] ) ].integer ), depth + 1, active );

	};

	if ( base::same_text ( kind, L"CNmLayerBlendNode" ) )
		return follow ( L"m_nBaseNodeIdx" );

	if ( base::same_text ( kind, L"CNmReferencedGraphNode" ) ) {

		const nm_graph* child = referenced_graph ( graph, values, node );

		if ( child ) {

			nm_graph_values inner;
			base::list < int32_t > inner_active;

			referenced_graph_values ( graph, values, *child, inner );

			if ( evaluate_nm_graph ( *child, inner, inner_active ) >= 0 )
				return node;

		}

		return follow ( L"m_nFallbackNodeIdx" );

	}

	if ( base::same_text ( kind, L"CNmStateNode" ) )
		return follow ( L"m_nChildNodeIdx" );

	if ( base::same_text ( kind, L"CNmStateMachineNode" ) ) {

		int32_t states = tree_child ( tree, item.item, L"m_stateDefinitions" );
		int32_t count = states >= 0 ? tree.items [ static_cast < size_t > ( states ) ].children.count ( ) : 0;
		int32_t current = -1;

		for ( int32_t k = 0; k < count && current < 0; k++ ) {

			int32_t entry = static_cast < int32_t > ( tree_number ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( k ) ], L"m_nEntryConditionNodeIdx", -1.0 ) );

			if ( entry >= 0 && graph_condition ( graph, values, entry, depth + 1 ) )
				current = k;

		}

		bool entered = current >= 0;

		if ( current < 0 )
			current = static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nDefaultStateIndex", -1.0 ) );

		if ( !entered && current >= 0 && current < count ) {

			int32_t transitions = tree_child ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( current ) ], L"m_transitionDefinitions" );
			int32_t next = -1;

			for ( int32_t t = 0; transitions >= 0 && t < tree.items [ static_cast < size_t > ( transitions ) ].children.count ( ) && next < 0; t++ ) {

				int32_t transition = tree.items [ static_cast < size_t > ( transitions ) ].children [ static_cast < size_t > ( t ) ];
				int32_t condition = static_cast < int32_t > ( tree_number ( tree, transition, L"m_nConditionNodeIdx", -1.0 ) );

				if ( condition >= 0 && graph_condition ( graph, values, condition, depth + 1 ) )
					next = static_cast < int32_t > ( tree_number ( tree, transition, L"m_nTargetStateIdx", -1.0 ) );

			}

			if ( next >= 0 && next < count )
				current = next;

		}

		if ( current >= 0 && current < count ) {

			int32_t mark = active.count ( );
			int32_t found = graph_pose ( graph, values, static_cast < int32_t > ( tree_number ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( current ) ], L"m_nStateNodeIdx", -1.0 ) ), depth + 1, active );

			if ( found >= 0 )
				return found;

			while ( active.count ( ) > mark )
				active.pop ( );

		}

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			for ( int32_t k = 0; k < count; k++ ) {

				int32_t state = tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( k ) ];
				int32_t entry = static_cast < int32_t > ( tree_number ( tree, state, L"m_nEntryConditionNodeIdx", -1.0 ) );

				if ( pass == 0 && !( entry >= 0 && graph_condition ( graph, values, entry, depth + 1 ) ) )
					continue;

				int32_t mark = active.count ( );
				int32_t found = graph_pose ( graph, values, static_cast < int32_t > ( tree_number ( tree, state, L"m_nStateNodeIdx", -1.0 ) ), depth + 1, active );

				if ( found >= 0 )
					return found;

				while ( active.count ( ) > mark )
					active.pop ( );

			}

		}

		return -1;

	}

	if ( base::same_text ( kind, L"CNmParameterizedSelectorNode" ) || base::same_text ( kind, L"CNmParameterizedClipSelectorNode" ) )
		return option ( L"m_optionNodeIndices", static_cast < int32_t > ( graph_number ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_parameterNodeIdx", -1.0 ) ), depth + 1 ) ) );

	if ( base::same_text ( kind, L"CNmIDBasedClipSelectorNode" ) || base::same_text ( kind, L"CNmIDBasedSelectorNode" ) ) {

		const wchar_t* id = graph_id ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nParameterNodeIdx", -1.0 ) ), depth + 1 );
		int32_t ids = tree_child ( tree, item.item, L"m_optionIDs" );

		for ( int32_t k = 0; ids >= 0 && k < tree.items [ static_cast < size_t > ( ids ) ].children.count ( ); k++ )
			if ( base::same_text ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( ids ) ].children [ static_cast < size_t > ( k ) ] ) ].text.get ( ), id ) )
				return option ( L"m_optionNodeIndices", k );

		int32_t fallback = static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nFallbackNodeIdx", -1.0 ) );

		return fallback >= 0 ? graph_pose ( graph, values, fallback, depth + 1, active ) : option ( L"m_optionNodeIndices", 0 );

	}

	if ( base::contains_folded ( kind, L"Blend" ) && tree_child ( tree, item.item, L"m_sourceNodeIndices" ) >= 0 ) {

		double input = graph_number ( graph, values, static_cast < int32_t > ( tree_number ( tree, item.item, L"m_nInputParameterValueNodeIdx", -1.0 ) ), depth + 1 );
		int32_t parameterization = tree_child ( tree, item.item, L"m_parameterization" );
		int32_t ranges = parameterization >= 0 ? tree_child ( tree, parameterization, L"m_blendRanges" ) : -1;
		int32_t pick = 0;

		for ( int32_t k = 0; ranges >= 0 && k < tree.items [ static_cast < size_t > ( ranges ) ].children.count ( ); k++ ) {

			int32_t range = tree.items [ static_cast < size_t > ( ranges ) ].children [ static_cast < size_t > ( k ) ];
			int32_t span = tree_child ( tree, range, L"m_parameterValueRange" );
			double low = tree_number ( tree, span, L"m_flMin", 0.0 );
			double high = tree_number ( tree, span, L"m_flMax", 0.0 );

			if ( input >= low && input <= high )
				pick = static_cast < int32_t > ( tree_number ( tree, range, input - low <= high - input ? L"m_nInputIdx0" : L"m_nInputIdx1", 0.0 ) );

		}

		return option ( L"m_sourceNodeIndices", pick );

	}

	for ( int32_t link : item.links ) {

		if ( link == node || link < 0 || link >= graph.nodes.count ( ) )
			continue;

		const wchar_t* linked = graph.nodes [ static_cast < size_t > ( link ) ].kind.get ( );

		if ( base::contains_folded ( linked, L"ControlParameter" ) || base::contains_folded ( linked, L"Comparison" ) || base::contains_folded ( linked, L"Transition" ) || base::contains_folded ( linked, L"Condition" ) )
			continue;

		int32_t found = graph_pose ( graph, values, link, depth + 1, active );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

int32_t assets::evaluate_nm_graph ( const nm_graph& graph, const nm_graph_values& values, base::list < int32_t >& active ) {

	active.clear ( );

	return graph_pose ( graph, values, graph.root, 0, active );

}

const wchar_t* assets::graph_clip_path ( const nm_graph& graph, int32_t clip_node ) {

	if ( clip_node < 0 || clip_node >= graph.nodes.count ( ) )
		return nullptr;

	int32_t slot = graph.nodes [ static_cast < size_t > ( clip_node ) ].data_slot;

	return slot >= 0 && slot < graph.resources.count ( ) ? graph.resources [ static_cast < size_t > ( slot ) ].get ( ) : nullptr;

}

const assets::nm_graph* assets::referenced_graph ( const nm_graph& graph, const nm_graph_values& values, int32_t node ) {

	if ( !values.referenced )
		return nullptr;

	for ( int32_t k = 0; k < graph.referenced_nodes.count ( ) && k < values.referenced->count ( ); k++ )
		if ( graph.referenced_nodes [ static_cast < size_t > ( k ) ] == node && !( *values.referenced ) [ static_cast < size_t > ( k ) ].nodes.empty ( ) )
			return &( *values.referenced ) [ static_cast < size_t > ( k ) ];

	return nullptr;

}

void assets::referenced_graph_values ( const nm_graph& parent, const nm_graph_values& values, const nm_graph& child, nm_graph_values& out ) {

	default_graph_values ( child, out );

	for ( int32_t c = 0; c < child.parameters.count ( ); c++ )
		for ( int32_t p = 0; p < parent.parameters.count ( ) && p < values.text.count ( ) && p < values.numbers.count ( ); p++ )
			if ( base::same_text ( child.parameters [ static_cast < size_t > ( c ) ].get ( ), parent.parameters [ static_cast < size_t > ( p ) ].get ( ) ) ) {

				out.text [ static_cast < size_t > ( c ) ] = values.text [ static_cast < size_t > ( p ) ];
				out.numbers [ static_cast < size_t > ( c ) ] = values.numbers [ static_cast < size_t > ( p ) ];

			}

}

const wchar_t* assets::graph_clip_path ( const nm_graph& graph, const nm_graph_values& values, int32_t clip_node ) {

	const nm_graph* child = referenced_graph ( graph, values, clip_node );

	if ( !child )
		return graph_clip_path ( graph, clip_node );

	nm_graph_values inner;
	base::list < int32_t > active;

	referenced_graph_values ( graph, values, *child, inner );

	return graph_clip_path ( *child, evaluate_nm_graph ( *child, inner, active ) );

}