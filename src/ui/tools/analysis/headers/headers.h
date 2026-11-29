#pragma once

#include "ui/core/app/app.h"
#include "typelib/store/store.h"
#include "typelib/targets/targets.h"

namespace ui {

	struct header_import {

		const typelib::store* db = nullptr;
		bool wide = true;
		base::list < uint32_t > alias;
		base::list < base::text > names;
		base::list < int32_t > pending;

	};

	typelib::target_kind header_target ( const loader::binary& file );

	void prepare_header_import ( header_import& state, const typelib::store& db, bool wide );

	bool known_word_size ( const wchar_t* word, bool wide, int64_t size );

	void widen_name ( const char* text, base::list < wchar_t >& out );

	void append_wide ( base::list < wchar_t >& out, const wchar_t* text );

	const wchar_t* record_import_name ( header_import& state, int32_t record );

	void builtin_lowered ( header_import& state, int32_t type, base::list < wchar_t >& out, int64_t& count );

	void pointer_lowered ( header_import& state, int32_t pointee, base::list < wchar_t >& out, int32_t depth );

	void lowered_type ( header_import& state, int32_t type, base::list < wchar_t >& out, int64_t& count, int32_t depth );

	void import_fields ( header_import& state, int32_t record, int64_t base, const wchar_t* owner, base::list < user_field >& out, int32_t depth );

	bool prototype_text ( header_import& state, int32_t function, base::list < wchar_t >& out );

	void plain_import_name ( const wchar_t* name, base::list < char >& out );

}
