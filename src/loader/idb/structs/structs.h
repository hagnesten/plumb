#pragma once

#include "base/types/types.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint32_t struct_union = 0x2;

	constexpr uint32_t flag_struct = 0x60000000;

	constexpr uint64_t struct_slot = 3;

	constexpr uint64_t enum_slot = 11;

	constexpr uint64_t string_slot = 16;

	constexpr uint32_t operand_offset = 5;

	constexpr uint32_t operand_enum = 8;

	void list_nodes ( const database& data, const char* name, base::list < uint64_t >& out );

	uint64_t struct_size ( const database& data, uint64_t node );

	uint32_t enum_width ( const database& data, uint64_t node );

	void read_enum_members ( database& data, uint64_t node, uint64_t mask, enum_entry& out );

	bool read_struct ( database& data, uint64_t node, struct_entry& out );

	void read_member_type ( database& data, uint64_t member, member_entry& out );

	void read_structs ( database& data );

	void read_enums ( database& data );

}
