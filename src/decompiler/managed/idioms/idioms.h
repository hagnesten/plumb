#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	bool local_store_of ( const method_state& state, int32_t statement, int64_t& local, int32_t& value );

	bool disposes ( const method_state& state, int32_t node, int64_t local );

	bool dispose_block ( const method_state& state, int32_t list, int64_t local );

	bool finally_only ( const method_state& state, int32_t statement );

	bool current_of ( const method_state& state, int32_t node, int64_t local );

	bool match_foreach_enumerator ( method_state& state, int32_t list, int32_t index );

	bool match_foreach_array ( method_state& state, int32_t list, int32_t index );

	bool match_using ( method_state& state, int32_t list, int32_t index );

	bool match_lock ( method_state& state, int32_t list, int32_t index );

	bool arm_returns ( method_state& state, int32_t list, int64_t local, bool commit );

	bool sink_returns ( method_state& state, int32_t list, int32_t index );

	void apply_idioms ( method_state& state, int32_t list, int32_t depth );

	bool initializer_value ( const method_state& state, int32_t node, int32_t depth );

	bool consistent_prefix ( const method_state& state, uint32_t prefix );

	void hoist_chain ( method_state& state );

	void mark_outs_node ( method_state& state, int32_t node, base::list < uint8_t >& assigned, int32_t depth );

	void mark_outs_list ( method_state& state, int32_t list, base::list < uint8_t >& assigned );

	void mark_outs ( method_state& state );

	void apply_all_idioms ( method_state& state );

}
