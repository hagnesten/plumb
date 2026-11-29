#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	machine_kind machine_of ( const loader::clr::model& source, int32_t method, int32_t& move );

	bool self_field ( const method_state& state, int32_t node, const char* name );

	bool self_field_prefix ( const method_state& state, int32_t node, const char* prefix );

	bool state_value ( const method_state& state, int32_t node, int64_t local );

	bool state_test ( const method_state& state, int32_t condition, int64_t local, int64_t value, bool& result );

	int32_t follow_dispatch ( const method_state& state, int32_t block, int64_t local, int64_t value, int32_t depth );

	bool fold_state_branches ( method_state& state, int64_t local, int64_t value );

	void dissolve_region ( method_state& state, int32_t region );

	bool tree_calls ( const method_state& state, int32_t node, const char* name, int32_t depth );

	bool block_calls ( const method_state& state, int32_t block, const char* name, int32_t depth );

	int32_t find_call ( const method_state& state, int32_t node, const char* name, int32_t depth );

	bool rewrite_awaits ( method_state& state );

	bool rewrite_results ( method_state& state );

	bool rewrite_yields ( method_state& state, int64_t local );

	void drop_machinery ( method_state& state, int64_t local );

	bool rewrite_machine ( method_state& state );

	void propagate_copies ( method_state& state, int32_t list, int32_t depth );

	void finish_machine ( method_state& state );

}
