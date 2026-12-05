#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"

namespace decompiler {

	void callee_order ( const analysis::database& db, base::list < int32_t >& out );

}
