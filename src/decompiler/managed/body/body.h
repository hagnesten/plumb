#pragma once

#include "decompiler/managed/model/model.h"

namespace decompiler::managed {

	bool prepare_method ( method_state& state, const loader::clr::model& source, const loader::binary& file, int32_t method );

	bool decode_body ( method_state& state );

	void read_locals ( method_state& state );

	void build_blocks ( method_state& state );

	void build_scopes ( method_state& state );

	int32_t block_of ( const method_state& state, uint32_t offset );

	int32_t scope_at ( const method_state& state, uint32_t offset );

	bool scope_within ( const method_state& state, int32_t inner, int32_t outer );

	int32_t child_scope ( const method_state& state, int32_t inner, int32_t outer );

	bool block_ends ( uint16_t code );

}
