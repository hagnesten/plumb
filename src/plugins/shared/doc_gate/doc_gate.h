#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace doc_gate {

	typedef bool ( *extra_check ) ( const uint8_t* before, uint64_t before_size, const uint8_t* after, uint64_t after_size );

	struct gate_totals {

		int32_t files = 0;
		int32_t loaded = 0;
		int32_t identical = 0;
		int32_t extra_same = 0;
		int32_t skipped = 0;
		int64_t original_bytes = 0;
		int64_t written_bytes = 0;

	};

	bool run_roundtrip ( const wchar_t* archive_path, const wchar_t* extension, extra_check extra, gate_totals& totals, base::list < char >& report );

}