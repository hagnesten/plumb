#pragma once

#include "assets/kv3/kv3.h"

namespace assets {

	constexpr int32_t material_param_int = 0;

	constexpr int32_t material_param_float = 1;

	constexpr int32_t material_param_vector = 2;

	constexpr int32_t material_param_texture = 3;

	constexpr int32_t material_param_attribute = 4;

	struct material_param {

		int32_t kind = 0;
		base::text name;
		base::text value;

	};

	struct material_info {

		base::text name;
		base::text shader;
		base::list < material_param > params;

	};

	extern const wchar_t* const material_section_names [ 5 ];

	bool read_material ( const uint8_t* data, uint64_t size, material_info& out );

	void material_vector_text ( const kv3_document& document, int32_t node, base::writer& out );

}