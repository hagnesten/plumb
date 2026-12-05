#pragma once

#include "render/canvas/canvas.h"

namespace ui {

	int32_t name_tail_start ( const wchar_t* text, int32_t length );

	void fit_compose ( const wchar_t* text, int32_t head, int32_t tail, const wchar_t* rest, int32_t rest_length, wchar_t* out );

	int32_t fit_head ( render::canvas& c, const wchar_t* text, int32_t tail, const wchar_t* rest, int32_t rest_length, render::font role, float room, wchar_t* out );

	bool fit_name_middle ( render::canvas& c, const wchar_t* text, render::font role, float room, wchar_t* out, int32_t capacity );

}