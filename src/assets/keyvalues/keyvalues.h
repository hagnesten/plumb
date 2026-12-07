#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	constexpr int32_t keyvalues_depth_limit = 64;

	struct kv_node {

		base::text key;
		base::text value;
		int32_t parent = -1;
		int32_t first = -1;
		int32_t last = -1;
		int32_t next = -1;
		bool block = false;

	};

	struct kv_tree {

		base::list < kv_node > nodes;

	};

	bool kv_token ( const uint8_t* data, uint64_t size, uint64_t& at, base::list < wchar_t >& out, bool& quoted );

	bool parse_keyvalues ( const uint8_t* data, uint64_t size, kv_tree& out );

	int32_t kv_find ( const kv_tree& tree, int32_t node, const wchar_t* key );

	const wchar_t* kv_value ( const kv_tree& tree, int32_t node, const wchar_t* key );

	int32_t kv_path ( const kv_tree& tree, int32_t node, const wchar_t* const* keys, int32_t count );

}