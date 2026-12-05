#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace host {

	void bench_line ( base::list < char >& out, const wchar_t* step, double milliseconds, const wchar_t* detail );

	bool gauge_bench_mode ( );

}
