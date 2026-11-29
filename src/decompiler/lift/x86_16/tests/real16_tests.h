#pragma once

#include "decompiler/namer/namer.h"
#include "analysis/database/database.h"
#include "base/list/list.h"

namespace decompiler {

	struct real16_test_names : namer {

		const analysis::database* db = nullptr;

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

		bool literal ( uint64_t address, wchar_t* out, int32_t room ) override;

	};

	struct real16_case {

		uint64_t function;
		const wchar_t* text;

	};

	extern const uint8_t real16_sample [ ];

	extern const int32_t real16_sample_size;

	extern const real16_case real16_cases [ ];

	extern const int32_t real16_case_count;

	bool real16_contains ( const base::list < wchar_t >& text, const wchar_t* wanted );

	bool real16_decompile_text ( const analysis::database& db, uint64_t function, base::list < wchar_t >& out );

	int32_t real16_self_test ( wchar_t* report, int32_t room );

}
