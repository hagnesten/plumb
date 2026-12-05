#pragma once

#include "ui/core/app/app.h"

namespace ui {

	enum class bin_page : int32_t {

		HEADERS,
		SECTIONS,
		IMPORTS,
		EXPORTS,
		RELOCATIONS,
		RESOURCES,
		CERTIFICATES,
		DEBUG,
		NOTES,
		SIGNATURE,
		ENTROPY,
		DETECTION,
		RULES,
		COUNT,

	};

	enum class bin_format : int32_t {

		NONE,
		PE,
		ELF,
		MACHO,

	};

	struct bin_page_set {

		int32_t count;
		bin_page pages [ 12 ];

	};

	extern const wchar_t* const bin_page_names [ static_cast < int32_t > ( bin_page::COUNT ) ];

	extern const bin_page_set bin_page_sets [ 4 ];

	constexpr int32_t bin_entropy_blocks = 512;

	constexpr int32_t bin_icon_slot = 511;

}
