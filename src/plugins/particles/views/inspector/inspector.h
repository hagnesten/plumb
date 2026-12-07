#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr float editor_key_width = 0.5f;

	constexpr float editor_value_least = 172.0f;

	constexpr float editor_key_least = 72.0f;

	constexpr int32_t editor_value_depth = 6;

	constexpr float editor_swatch = 12.0f;

	double editor_step ( double value, bool whole );

	bool editor_enum_like ( const wchar_t* text );

	bool editor_input_class ( const assets::schema_class* owner );

	bool editor_advanced_key ( const wchar_t* key );

}