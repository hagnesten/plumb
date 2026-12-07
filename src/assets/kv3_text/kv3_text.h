#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "assets/kv3_edit/kv3_edit.h"

namespace assets {

	constexpr const char* kv3_text_header = "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->";

	constexpr int32_t kv3_flag_count = 6;

	extern const wchar_t* const kv3_flag_names [ kv3_flag_count ];

	struct kv3_text_reader {

		const wchar_t* text = nullptr;
		int32_t length = 0;
		int32_t at = 0;
		int32_t line = 1;
		base::text problem;

	};

	void kv3_text_item ( const kv3_tree& tree, int32_t item, int32_t depth, base::list < wchar_t >& out );

	void kv3_write_text ( const kv3_tree& tree, base::list < char >& out );

	void kv3_text_skip ( kv3_text_reader& reader );

	bool kv3_text_value ( kv3_text_reader& reader, kv3_tree& tree, int32_t parent, const wchar_t* key, int32_t depth );

	bool kv3_read_text ( const uint8_t* data, uint64_t size, kv3_tree& out, base::text& problem );

	bool kv3_trees_equal ( const kv3_tree& a, int32_t left, const kv3_tree& b, int32_t right, bool types, base::writer& where );

	void kv3_short_value ( const kv3_tree& tree, int32_t item, base::writer& out );

	void kv3_tree_diff ( const kv3_tree& before, int32_t left, const kv3_tree& after, int32_t right, const wchar_t* path, base::list < base::text >& out, int32_t limit );

}