#pragma once

#include "render/typeface/typeface.h"

namespace render {

	struct symbol_pen {

		outline* shape = nullptr;
		float width = 1.3f;

		void polygon ( const float* points, int32_t count, bool hole );

		void dot ( float x, float y, float radius );

		void line ( float x0, float y0, float x1, float y1 );

		void path ( const float* points, int32_t count, bool closed );

		void ring ( float x, float y, float radius );

		void arc ( float x, float y, float radius, float from, float to );

		void box ( float x0, float y0, float x1, float y1 );

	};

	constexpr float symbol_units = 16.0f;

	bool symbol_outline ( uint32_t code, outline& out );

}
