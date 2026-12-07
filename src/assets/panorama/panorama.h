#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/kv3/kv3.h"
#include "base/writer/writer.h"

namespace assets {

	enum class source_kind : int32_t {

		NONE,
		LAYOUT,
		STYLE,
		SCRIPT,
		TYPESCRIPT,
		VECTOR,
		KEYVALUES,
		TEXT,

	};

	constexpr int32_t source_text_limit = 64 * 1024 * 1024;

	const wchar_t* source_kind_name ( source_kind kind );

	const wchar_t* source_kind_extension ( source_kind kind );

	void append_utf8 ( const uint8_t* data, uint64_t size, base::list < wchar_t >& out );

	void append_wide ( const wchar_t* text, base::list < wchar_t >& out );

	int32_t kv3_child_named ( const kv3_document& document, int32_t node, const wchar_t* key );

	void layout_attribute_value ( const kv3_document& document, int32_t value, base::list < wchar_t >& out );

	void layout_node ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out );

	void append_number ( const base::writer& number, base::list < wchar_t >& out );

	void kv3_text_scalar ( const kv3_document& document, int32_t node, base::list < wchar_t >& out );

	void kv3_text ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out );

	void format_css ( base::list < wchar_t >& text );

	bool panorama_source ( const uint8_t* data, uint64_t size, const wchar_t* path, source_kind& kind, base::list < wchar_t >& out );

	bool keyvalues_source ( const uint8_t* data, uint64_t size, base::list < wchar_t >& out );

}