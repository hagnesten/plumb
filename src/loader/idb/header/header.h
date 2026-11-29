#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	extern const uint32_t section_slots [ 6 ];

	extern const uint32_t checksum_slots [ 6 ];

	extern const wchar_t* const section_titles [ 6 ];

	extern const uint32_t early_section_slots [ 6 ];

	extern const uint32_t early_checksum_slots [ 6 ];

	bool is_database ( const uint8_t* data, uint64_t size );

	bool unsigned_header ( const uint8_t* data, uint64_t size );

	void checksum_notes ( const file_header& header, base::list < base::text >& notes );

	bool is_database_file ( const wchar_t* path );

	bool is_unpacked_file ( const wchar_t* path );

	bool read_header ( const uint8_t* data, uint64_t size, file_header& out, base::writer& problem );

	bool read_section ( const uint8_t* data, uint64_t size, section_entry& entry, base::list < uint8_t >& out, base::writer& problem );

	bool unpack_section ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out );

}
