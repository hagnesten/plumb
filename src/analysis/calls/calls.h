#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"

namespace analysis {

	void direct_callees ( const database& db, int32_t index, base::list < int32_t >& out );

	void call_graph ( const database& db, base::list < base::list < int32_t > >& callees, base::list < base::list < int32_t > >& callers );

}
