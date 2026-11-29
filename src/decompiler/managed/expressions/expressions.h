#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	sig_type node_type ( const method_state& state, int32_t index );

	value_kind node_value ( const method_state& state, int32_t index );

	int32_t make_load ( method_state& state, node_kind kind, int64_t index );

	int32_t make_unary ( method_state& state, op_kind op, int32_t a );

	int32_t make_binary ( method_state& state, op_kind op, int32_t a, int32_t b, bool unsigned_op );

	int32_t make_compare ( method_state& state, op_kind op, int32_t a, int32_t b, bool unsigned_op );

	int32_t make_truth ( method_state& state, int32_t a );

	bool negatable ( const method_state& state, int32_t a, int32_t depth );

	int32_t negate ( method_state& state, int32_t a );

	int32_t make_logic ( method_state& state, bool both, int32_t a, int32_t b );

	int32_t make_ternary ( method_state& state, int32_t condition, int32_t yes, int32_t no );

	int32_t coerce ( method_state& state, int32_t index, const sig_type& type );

	int32_t make_convert ( method_state& state, int32_t a, value_kind target, bool unsigned_source, bool checked );

	bool implicit_widening ( value_kind from, value_kind to );

	bool enum_type ( const method_state& state, const sig_type& type );

	value_kind unsigned_twin ( value_kind kind );

	value_kind convert_source ( const method_state& state, const il_node& item );

	int32_t as_unsigned ( method_state& state, int32_t value );

	op_kind flipped ( op_kind op );

	op_kind swapped ( op_kind op );

}
