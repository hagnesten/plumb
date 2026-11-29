#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	bool display_type ( const loader::clr::model& source, int32_t type );

	bool display_local ( const method_state& state, int64_t local );

	int32_t capture_index ( method_state& state, int32_t field, const char* name, const sig_type& type );

	bool link_field ( const char* name );

	bool self_chain ( const method_state& state, int32_t node, int32_t depth );

	void capture_nodes ( method_state& state );

	bool capture_removable ( method_state& state, int32_t statement );

	void drop_captures ( method_state& state, int32_t list );

	void rewrite_captures ( method_state& state );

}
