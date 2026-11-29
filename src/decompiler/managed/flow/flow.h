#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	void block_targets ( const il_block& item, base::list < int32_t >& out );

	void build_edges ( method_state& state );

	bool is_scope_entry ( const method_state& state, int32_t block );

	bool empty_jump ( const method_state& state, int32_t block );

	void thread_jumps ( method_state& state );

	bool merge_conditions ( method_state& state );

	void solve_dominators ( const base::list < base::list < int32_t > >& forward, const base::list < base::list < int32_t > >& backward, int32_t entry, base::list < int32_t >& idom, base::list < int32_t >& rank );

	void compute_dominators ( method_state& state );

	void compute_post_dominators ( method_state& state );

	bool dominates ( const method_state& state, int32_t a, int32_t b );

	void find_loops ( method_state& state );

	int32_t common_scope ( const method_state& state, int32_t a, int32_t b );

	int32_t reach_count ( const method_state& state, int32_t from, int32_t to, int32_t scope, int32_t avoid, bool& found );

	bool analyze_flow ( method_state& state );

}
