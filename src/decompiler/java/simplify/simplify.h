#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	bool is_boolean_node ( const method_state& state, int32_t tree );

	int32_t negate ( method_state& state, int32_t condition );

	int32_t make_logic ( method_state& state, bool both, int32_t a, int32_t b );

	bool same_guards ( const method_state& state, int32_t a, int32_t b );

	bool thread_jumps ( method_state& state );

	bool merge_chains ( method_state& state );

	bool collapse_conditions ( method_state& state );

	bool form_ternaries ( method_state& state );

	bool effects_before ( const method_state& state, int32_t tree, int32_t variable, bool& found );

	int32_t use_step ( const method_state& state, const block& item, int32_t from, int32_t variable );

	bool can_move ( const method_state& state, const block& item, int32_t from, int32_t to, int32_t value );

	bool inline_temps ( method_state& state );

	bool drop_dead ( method_state& state );

	void simplify_flow ( method_state& state );

}
