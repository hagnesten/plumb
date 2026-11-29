#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	constexpr uint64_t name_key = 1ull << 40;

	constexpr uint64_t scope_key = 2ull << 40;

	void types_append_list ( base::list < wchar_t >& out, const base::list < wchar_t >& text );

	void types_attach ( base::list < wchar_t >& out, const base::list < wchar_t >& declarator );

	void types_wrap ( base::list < wchar_t >& out, const base::list < wchar_t >& declarator );

	void render_type ( context& state, int32_t die, base::list < wchar_t >& out );

	void render ( context& state, int32_t die, const base::list < wchar_t >& declarator, base::list < wchar_t >& out, int32_t depth );

	void type_text ( context& state, const form_value& type, base::text& out );

	void named_text ( context& state, int32_t die, base::list < wchar_t >& out );

	void scope_prefix ( context& state, int32_t die, base::list < wchar_t >& out );

	void plain_name ( context& state, const die_view& view, base::list < wchar_t >& out );

	bool cached_name ( context& state, const die_view& view, base::text& out );

	void qualified_name ( context& state, const die_view& view, base::list < wchar_t >& out );

	bool remembered ( context& state, uint64_t key, base::list < wchar_t >& out );

	void remember ( context& state, uint64_t key, const base::list < wchar_t >& text );

	bool pointer_like ( uint32_t tag );

	bool scope_tag ( uint32_t tag );

	const wchar_t* anonymous_name ( uint32_t tag );

	uint64_t member_offset ( const context& state, const form_value& value );

	void collect_record ( context& state, const die_view& view );

	void finish_records ( context& state );

	uint64_t record_key ( record_kind kind, const wchar_t* name, uint64_t size, int32_t file, uint32_t line );

}
