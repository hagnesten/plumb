#pragma once

#include "analysis/managed/managed.h"

namespace analysis {

	int32_t jvm_owner ( const loader::binary& file, uint64_t address );

	uint64_t jvm_call_target ( const loader::binary& file, uint64_t address, uint32_t index );

	void jvm_refs ( const loader::binary& file, const managed_ins& ins, base::list < managed_ref >& out );

	void jvm_roots ( const loader::binary& file, uint64_t code, base::list < uint64_t >& out );

}
