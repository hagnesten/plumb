#pragma once

#include "analysis/managed/managed.h"

namespace analysis {

	uint64_t cil_call_target ( const loader::binary& file, uint32_t token );

	void cil_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out );

	void cil_roots ( const loader::binary& file, uint64_t code, base::list < uint64_t >& out );

}
