#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	uint64_t arm64_check_cookie ( const analysis::database& db, uint64_t function );

	bool arm64_block_dies ( const analysis::database& db, const base::list < arm64::instruction >& list );

}
