#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	void child_lists ( const method_state& state, int32_t statement, base::list < int32_t >& out );

	void statement_roots ( const method_state& state, int32_t statement, base::list < int32_t >& out );

	int32_t node_count ( const method_state& state, int32_t node, node_kind kind, int64_t index, int32_t depth );

	int32_t statement_count ( const method_state& state, int32_t statement, node_kind kind, int64_t index );

	int32_t list_count ( const method_state& state, int32_t list, node_kind kind, int64_t index );

	int32_t store_count ( const method_state& state, int32_t list, node_kind kind, int64_t index );

	bool is_store_to ( const method_state& state, int32_t statement, node_kind kind, int64_t index );

	bool is_variable ( const method_state& state, int32_t node, node_kind kind, int64_t index );

	int32_t last_real ( const method_state& state, int32_t list );

	int32_t next_real ( const method_state& state, int32_t list, int32_t position );

	int32_t first_real ( const method_state& state, int32_t list );

	void remove_item ( method_state& state, int32_t list, int32_t statement );

	bool call_named ( const method_state& state, int32_t node, const char* name, int32_t count );

	int32_t call_receiver ( const method_state& state, int32_t node );

	bool pure_tree ( const method_state& state, int32_t node, int32_t depth );

	void replace_node ( method_state& state, int32_t tree, int32_t from, int32_t to, int32_t depth );

	int32_t method_count ( const method_state& state, node_kind kind, int64_t index );

	int32_t find_variable ( const method_state& state, int32_t tree, node_kind kind, int64_t index, int32_t depth );

}
