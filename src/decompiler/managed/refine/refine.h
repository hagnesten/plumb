#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	void refine ( method_state& state, int32_t list );

	void strip_return ( method_state& state );

	void trim_goto ( method_state& state, int32_t list, int32_t block, int32_t depth );

	void drop_leave_gotos ( method_state& state, int32_t list, int32_t depth );

	void mark_gotos ( method_state& state, int32_t list, int32_t depth );

	void relabel ( method_state& state );

	void refine_loop ( method_state& state, int32_t list, int32_t index );

	bool refine_for ( method_state& state, int32_t list, int32_t index );

	bool refine_return ( method_state& state, int32_t list, int32_t index );

	void refine_try ( method_state& state, int32_t statement );

	bool has_continue ( const method_state& state, int32_t list );

	void strip_continue ( method_state& state, int32_t list );

	void real_items ( const method_state& state, int32_t list, base::list < int32_t >& out );

	bool hidden_label ( const method_state& state, int32_t statement );

	bool simple_value ( const method_state& state, int32_t node );

	bool only_statement ( const method_state& state, int32_t list, statement_kind kind, int32_t& found );

	bool local_store ( const method_state& state, int32_t statement, int64_t& local );

	bool uses_local ( const method_state& state, int32_t tree, int64_t local );

}
