#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	struct type_hints {

		base::list < java_type > hints;
		base::list < uint8_t > seen;
		bool collect = true;

	};

	java_type node_type ( const method_state& state, int32_t tree );

	java_type target_type ( const method_state& state, int32_t target );

	void fit_value ( method_state& state, int32_t tree, const java_type& expected, type_hints& hints );

	void simplify_compare ( method_state& state, int32_t tree );

	void walk_types ( method_state& state, int32_t tree, type_hints& hints );

	void walk_step ( method_state& state, const step& entry, type_hints& hints );

	void type_pass ( method_state& state, type_hints& hints );

	void retype ( method_state& state );

}
