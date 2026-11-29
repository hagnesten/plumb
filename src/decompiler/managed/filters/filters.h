#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	struct filter_scope_env {

		base::list < int32_t > kinds;
		base::list < int64_t > indexes;
		base::list < int32_t > values;

	};

	int32_t filter_lookup ( const method_state& state, const filter_scope_env& env, int32_t node );

	int32_t substitute ( method_state& state, const filter_scope_env& env, int32_t node, int32_t depth );

	bool exception_value ( const method_state& state, int32_t node, uint32_t& token );

	int32_t filter_value ( method_state& state, int32_t block, int32_t scope, int32_t& variable, filter_scope_env env, int32_t depth );

	void rename_exception ( method_state& state, int32_t node, uint32_t type, int32_t depth );

	int32_t build_filter ( method_state& state, int32_t scope, int32_t& variable, uint32_t& type );

}
