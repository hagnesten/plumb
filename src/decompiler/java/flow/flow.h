#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	void build_edges ( method_state& state );

	void solve_dominators ( const base::list < base::list < int32_t > >& forward, const base::list < base::list < int32_t > >& backward, int32_t entry, base::list < int32_t >& idom, base::list < int32_t >& rank );

	void compute_dominators ( method_state& state );

	void compute_post_dominators ( method_state& state );

	bool dominates ( const method_state& state, int32_t a, int32_t b );

	bool scope_within ( const method_state& state, int32_t scope, int32_t outer );

	int32_t child_scope ( const method_state& state, int32_t scope, int32_t outer );

	int32_t common_scope ( const method_state& state, int32_t a, int32_t b );

	void find_loops ( method_state& state );

	int32_t reach_count ( const method_state& state, int32_t from, int32_t to, int32_t scope, int32_t avoid, bool& found );

	bool is_exit ( const block& item );

	int32_t live_blocks ( const method_state& state );

}
