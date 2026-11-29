#pragma once

#include "analysis/database/database.h"

namespace analysis {

	bool owns_address ( const database& db, const function_info& item, uint64_t address );

	bool range_returns ( const database& db, const function_info& item, uint64_t start, uint64_t end, bool& ended );

	bool never_returns ( const database& db, const function_info& item );

	void push_callers ( const database& db, uint64_t target, base::list < uint64_t >& sites );

	void find_noreturn ( database& db );

}
