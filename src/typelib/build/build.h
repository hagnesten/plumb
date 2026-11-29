#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "typelib/store/store.h"
#include "typelib/report/report.h"
#include "typelib/targets/targets.h"

namespace typelib {

	struct build_options {

		target_kind target = target_kind::WINDOWS_X64;
		base::list < base::text > includes;
		base::list < base::text > defines;

	};

	struct build_result {

		bool ok = false;
		int32_t files = 0;
		int64_t lines = 0;
		int64_t tokens = 0;
		int64_t expansions = 0;
		int32_t declarations = 0;
		int32_t skipped = 0;
		double preprocess_ms = 0.0;
		double parse_ms = 0.0;

	};

	bool build_file ( const wchar_t* path, const build_options& options, store& db, report& problems, build_result& result );

	bool build_text ( const char* text, int32_t length, const build_options& options, store& db, report& problems, build_result& result );

}
