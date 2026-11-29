#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	bool read_parts ( database& out, const uint8_t* index, uint64_t index_size, const uint8_t* flags, uint64_t flags_size, const uint8_t* types, uint64_t types_size, base::writer& problem );

	bool read_database ( const uint8_t* data, uint64_t size, database& out, base::writer& problem );

	bool read_unpacked ( const wchar_t* path, database& out, base::writer& problem );

	bool read_database ( const wchar_t* path, database& out, base::writer& problem );

}
