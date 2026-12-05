#pragma once

#include "ui/core/app/app.h"
#include "base/list/list.h"

namespace ui {

	int32_t fuzzy_score ( const wchar_t* text, const wchar_t* query );

	void keep_best ( base::list < palette_entry >& items, const palette_entry& entry, int32_t room );

	int32_t name_score ( const wchar_t* text, const wchar_t* query, int32_t bonus );

	int32_t match_marks ( const wchar_t* text, const wchar_t* query, bool* marks, int32_t room );

	void mark_matches ( render::canvas& c, const wchar_t* text, const wchar_t* query, render::font role, math::vec2 at, float limit, float height, render::color tint );

}