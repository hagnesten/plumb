#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	struct string_subject {

		node_kind kind = node_kind::INT;
		int64_t index = -1;
		int32_t node = -1;
		base::list < int64_t > derived;

	};

	bool subject_node ( const method_state& state, int32_t node, const string_subject& subject );

	bool derived_local ( const method_state& state, int32_t node, const string_subject& subject );

	bool string_test ( const method_state& state, int32_t node, const string_subject& subject, int32_t depth );

	bool literal_test ( const method_state& state, int32_t condition, int32_t& variable, uint32_t& token, bool& positive );

	bool null_test_of ( const method_state& state, int32_t condition, int32_t& variable );

	bool derived_store ( const method_state& state, const il_step& step, string_subject& subject );

	bool decision_block ( const method_state& state, int32_t block, string_subject& subject, bool head );

	bool match_string_switch ( method_state& state, int32_t head );

	void string_switches ( method_state& state );

}
