#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	struct segment_string {

		uint64_t id = 0;
		base::text text;

	};

	void read_segment_strings ( const database& data, base::list < segment_string >& out );

	const wchar_t* segment_string_at ( const base::list < segment_string >& strings, uint64_t id );

	void read_segments ( database& data );

}
