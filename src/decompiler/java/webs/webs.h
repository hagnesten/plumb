#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	struct use_site {

		int32_t node = -1;
		int32_t def = -1;
		uint64_t address = 0;

	};

	struct web_sets {

		int32_t words = 0;
		base::list < uint64_t > in;
		base::list < uint64_t > out;
		base::list < uint64_t > all;
		base::list < base::list < int32_t > > defs_of;

	};

	int32_t find_root ( method_state& state, int32_t def );

	void join_defs ( method_state& state, int32_t a, int32_t b );

	void collect_defs ( method_state& state, web_sets& sets );

	void solve_reaching ( method_state& state, web_sets& sets );

	void visit_uses ( method_state& state, int32_t tree, int32_t block, uint64_t address, const web_sets& sets, base::list < int32_t >& current, base::list < use_site >& uses );

	void resolve_uses ( method_state& state, const web_sets& sets, base::list < use_site >& uses );

	int32_t debug_name ( const method_state& state, int32_t storage, uint64_t address, bool def, java_type& type );

	void build_variables ( method_state& state );

	int32_t type_family ( const java_type& type );

	void merge_storages ( method_state& state );

	void count_variables ( method_state& state );

	void name_variables ( method_state& state );

	bool name_visible ( const method_state& state, const wchar_t* text, int32_t skip );

	void separate_lambda_names ( method_state& state );

}