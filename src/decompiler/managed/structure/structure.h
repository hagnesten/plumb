#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	bool build_structure ( method_state& state );

	void emit_range ( method_state& state, int32_t start, int32_t scope, int32_t follow, int32_t root, int32_t list, int32_t depth );

	void emit_steps ( method_state& state, int32_t block, int32_t list );

	int32_t flow_to ( method_state& state, int32_t target, int32_t follow, int32_t list, uint64_t address );

	void emit_goto ( method_state& state, int32_t list, int32_t target, uint64_t address );

	void emit_simple ( method_state& state, int32_t list, statement_kind kind, uint64_t address );

	int32_t emit_if ( method_state& state, int32_t block, int32_t scope, int32_t follow, int32_t list, int32_t depth );

	int32_t emit_switch ( method_state& state, int32_t block, int32_t scope, int32_t list, int32_t depth );

	int32_t emit_loop ( method_state& state, int32_t loop, int32_t scope, int32_t list, int32_t depth );

	int32_t emit_try ( method_state& state, int32_t region, int32_t list, int32_t depth );

	void emit_leftovers ( method_state& state, int32_t scope, int32_t list, int32_t depth );

	int32_t valid_merge ( const method_state& state, int32_t block, int32_t scope );

	int32_t innermost_loop ( const method_state& state );

	bool ends_flow ( const method_state& state, int32_t list );

	bool tree_has ( const method_state& state, int32_t tree, node_kind kind );

	int32_t region_continuation ( const method_state& state, int32_t region );

}
