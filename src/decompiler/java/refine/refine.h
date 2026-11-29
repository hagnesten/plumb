#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	struct list_tree {

		base::list < int32_t > parent_list;
		base::list < int32_t > parent_statement;
		base::list < int32_t > owner_list;
		base::list < uint8_t > in_loop;

	};

	bool is_real ( const method_state& state, int32_t index );

	int32_t first_real ( const method_state& state, int32_t list );

	int32_t last_real ( const method_state& state, int32_t list, int32_t before );

	void child_lists ( const method_state& state, int32_t index, base::list < int32_t >& out );

	bool has_continue ( const method_state& state, int32_t list, int32_t label, int32_t depth );

	bool lone_break ( const method_state& state, int32_t list );

	bool lone_continue ( const method_state& state, int32_t list );

	bool is_lvalue ( const method_state& state, int32_t tree );

	void refine_loop ( method_state& state, int32_t list, int32_t position );

	void refine_assignment ( method_state& state, statement& item );

	bool refine_increment ( method_state& state, int32_t list, int32_t position );

	bool refine_synchronized ( method_state& state, int32_t list, int32_t position );

	bool refine_builder ( method_state& state, int32_t list, int32_t position );

	int32_t builder_concat ( method_state& state, int32_t tree );

	void rewrite_concats ( method_state& state, int32_t tree );

	void refine_list ( method_state& state, int32_t list );

	void build_tree ( const method_state& state, list_tree& tree );

	bool statement_refs ( const method_state& state, int32_t index, int32_t variable, bool deep );

	void declare_variables ( method_state& state );

	void refine ( method_state& state );

}
