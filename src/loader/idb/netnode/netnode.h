#pragma once

#include "base/types/types.h"
#include "base/text/text.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	struct node_key {

		uint8_t bytes [ 24 ] = { };
		uint32_t size = 0;

	};

	uint32_t node_width ( const database& data );

	void make_key ( const database& data, node_key& out, uint64_t node, uint8_t tag );

	void make_key ( const database& data, node_key& out, uint64_t node, uint8_t tag, uint64_t index );

	bool node_named ( const database& data, const char* name, uint64_t& node );

	int32_t node_value ( const database& data, uint64_t node, uint8_t tag );

	int32_t node_value ( const database& data, uint64_t node, uint8_t tag, uint64_t index );

	int32_t tag_first ( const database& data, uint64_t node, uint8_t tag );

	bool tag_member ( const database& data, int32_t index, uint64_t node, uint8_t tag );

	uint64_t record_index ( const database& data, int32_t index );

	uint64_t record_number ( const database& data, int32_t index );

	uint32_t record_size ( const database& data, int32_t index );

	bool record_text ( const database& data, int32_t index, base::text& out );

	bool utf8_text ( const uint8_t* bytes, uint32_t size, base::text& out );

	bool parse_node_key ( const database& data, int32_t index, uint64_t& node, uint8_t& tag, bool& has_index, uint64_t& item );

	uint64_t node_reference ( uint64_t stored );

	uint64_t packed_node ( const database& data, uint64_t stored );

}
