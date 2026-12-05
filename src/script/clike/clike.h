#pragma once

#include "script/engine/engine.h"

namespace script {

	struct c_type_word {

		const wchar_t* name;
		int32_t size;
		bool is_unsigned;

	};

	constexpr int32_t c_type_word_count = 44;

	extern const c_type_word c_type_words [ c_type_word_count ];

	const c_type_word* find_c_type_word ( const wchar_t* name );

}
