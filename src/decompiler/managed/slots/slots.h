#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	void inline_slots ( method_state& state );

	int32_t count_stores ( const method_state& state, node_kind kind, int64_t index );

	bool slot_value ( const method_state& state, int64_t slot, int32_t& value );

}
