#pragma once

#include "decompiler/managed/stack/stack.h"

namespace decompiler::managed {

	struct operator_entry {

		const char* name;
		op_kind op;
		bool unary;

	};

	extern const operator_entry operators [ 17 ];

	void lower_call ( method_state& state, const cil::instruction& ins, stack_frame& frame, bool virtual_call );

	void lower_new ( method_state& state, const cil::instruction& ins, stack_frame& frame );

	void lower_function ( method_state& state, const cil::instruction& ins, stack_frame& frame, bool virtual_call );

	void pick_shape ( method_state& state, il_node& item, const method_shape& shape, bool is_static );

	bool add_initializer ( method_state& state, stack_frame& frame, int32_t owner, int32_t element );

	int32_t make_element ( method_state& state, const char* name, int32_t skip, int32_t value, uint32_t token );

	bool initialize_array ( method_state& state, int32_t array, int32_t field );

	bool shared_on_top ( const stack_frame& frame, const method_state& state, int32_t value );

	bool delegate_owner ( const method_state& state, uint32_t owner );

}
