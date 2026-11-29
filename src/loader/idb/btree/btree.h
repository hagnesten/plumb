#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	extern const char tree_signature [ 10 ];

	extern const char early_signature [ 26 ];

	extern const char middle_signature [ 26 ];

	bool read_tree ( const uint8_t* data, uint64_t size, tree& out, base::writer& problem );

	bool read_tree_page ( const uint8_t* data, uint64_t size, tree& out, base::list < uint8_t >& seen, uint32_t page, int32_t depth, base::writer& problem );

	bool add_record ( tree& out, const uint8_t* page, uint32_t page_size, uint32_t offset, int32_t prefix_record, uint32_t indent );

	int32_t compare_keys ( const uint8_t* a, uint32_t a_size, const uint8_t* b, uint32_t b_size );

	int32_t lower_bound ( const tree& source, const uint8_t* key, uint32_t size );

	int32_t find_record ( const tree& source, const uint8_t* key, uint32_t size );

	bool record_starts ( const tree& source, int32_t index, const uint8_t* prefix, uint32_t size );

	const uint8_t* record_key ( const tree& source, int32_t index );

	const uint8_t* record_value ( const tree& source, int32_t index );

}
