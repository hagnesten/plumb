#pragma once

#include "base/types/types.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint32_t struct_union = 0x2;

	constexpr uint32_t flag_struct = 0x60000000;

	constexpr uint64_t struct_slot = 3;

	void list_nodes ( const database& data, const char* name, base::list < uint64_t >& out );

	bool read_struct ( database& data, uint64_t node, struct_entry& out );

	void read_member_type ( database& data, uint64_t member, member_entry& out );

	void read_structs ( database& data );

	void read_enums ( database& data );

}
