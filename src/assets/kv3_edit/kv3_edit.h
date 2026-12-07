#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3/kv3.h"

namespace assets {

	struct kv3_item {

		kv3_kind kind = kv3_kind::NONE;
		bool keyed = false;
		bool alive = true;
		base::text key;
		int64_t integer = 0;
		double real = 0.0;
		base::text text;
		base::list < uint8_t > blob;
		base::list < int32_t > children;
		int32_t parent = -1;
		uint32_t id = 0;
		uint8_t type = 0;
		uint8_t flag = 0;
		uint8_t element = 0;

	};

	struct kv3_tree {

		base::list < kv3_item > items;
		int32_t root = -1;
		uint32_t next_id = 1;

	};

	int32_t tree_copy_node ( const kv3_document& document, int32_t node, int32_t parent, kv3_tree& out );

	bool tree_from_document ( const kv3_document& document, kv3_tree& out );

	int32_t tree_emit_node ( const kv3_tree& tree, int32_t item, kv3_document& out );

	void tree_to_document ( const kv3_tree& tree, kv3_document& out );

	int32_t tree_add ( kv3_tree& tree, int32_t parent, int32_t position, kv3_kind kind, const wchar_t* key );

	int32_t tree_child ( const kv3_tree& tree, int32_t item, const wchar_t* key );

	int32_t tree_find_id ( const kv3_tree& tree, uint32_t id );

	int32_t tree_position ( const kv3_tree& tree, int32_t item );

	void tree_remove ( kv3_tree& tree, int32_t item );

	bool tree_move ( kv3_tree& tree, int32_t item, int32_t parent, int32_t position );

	int32_t tree_clone ( const kv3_tree& source, int32_t item, kv3_tree& target, int32_t parent, int32_t position );

	const wchar_t* tree_string ( const kv3_tree& tree, int32_t item, const wchar_t* key );

	double tree_number ( const kv3_tree& tree, int32_t item, const wchar_t* key, double fallback );

	void tree_set_number ( kv3_tree& tree, int32_t item, double value );

	void tree_set_string ( kv3_tree& tree, int32_t item, const wchar_t* value );

	void tree_set_bool ( kv3_tree& tree, int32_t item, bool value );

	int32_t tree_live_count ( const kv3_tree& tree );

}