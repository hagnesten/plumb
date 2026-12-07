#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr float editor_picker_height = 96.0f;

	constexpr float editor_hue_width = 14.0f;

	constexpr int32_t editor_picker_columns = 28;

	constexpr int32_t editor_picker_rows = 14;

	constexpr int32_t editor_hue_slices = 36;

	uint32_t editor_pack_rgb ( const double* rgb );

	bool editor_parse_hex ( const wchar_t* text, uint32_t& out );

	void editor_hex_text ( uint32_t packed, base::writer& out );

}