#pragma once

#include "decompiler/managed/model/model.h"
#include "base/writer/writer.h"

namespace decompiler::managed {

	bool resolve_member ( method_state& state, uint32_t token, member_ref& out );

	bool member_shape ( method_state& state, const member_ref& item, method_shape& out );

	sig_type member_field_type ( method_state& state, const member_ref& item );

	bool same_owner ( const method_state& state, uint32_t owner );

	uint64_t member_address ( const method_state& state, const member_ref& item );

	int32_t owner_type ( const method_state& state, uint32_t owner );

}
