#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint32_t function_tail = 0x8000;

	constexpr uint64_t user_type_flag = 0x02000000;

	constexpr uint64_t address_flags_slot = 8;

	void read_functions ( database& data );

	void read_prototypes ( database& data );

	int32_t function_starting ( const database& data, uint64_t address );

	const wchar_t* name_at ( const database& data, uint64_t address );

	void declaration_name ( const wchar_t* name, base::writer& out );

}
