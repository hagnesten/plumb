#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace analysis {

	enum class line_change : uint8_t {

		SAME,
		CHANGED,
		REMOVED,
		ADDED,

	};

	struct line_pair {

		int32_t left = -1;
		int32_t right = -1;
		line_change kind = line_change::SAME;

	};

	struct line_counts {

		int32_t same = 0;
		int32_t changed = 0;
		int32_t removed = 0;
		int32_t added = 0;

	};

	uint64_t line_hash ( const wchar_t* text, int32_t length );

	void align_lines ( const base::list < uint64_t >& left, const base::list < uint64_t >& right, base::list < line_pair >& out );

	line_counts count_changes ( const base::list < line_pair >& rows );

}
