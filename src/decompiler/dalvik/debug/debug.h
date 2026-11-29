#pragma once

#include "decompiler/dalvik/context/context.h"

namespace decompiler::dalvik {

	struct open_local {

		int32_t name = -1;
		java::java_type type;
		uint64_t start = 0;
		bool live = false;

	};

	void close_local ( java::method_state& state, base::list < open_local >& open, uint32_t reg, uint64_t address );

	void read_debug ( java::method_state& state, const dex_source& from );

}
