#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/lift/flags/flags.h"
#include "base/list/list.h"

namespace decompiler {

	using x86::mnemonic;

	int32_t call_arguments ( builder& b, const x86::instruction& ins );
	bool call_variadic ( builder& b, const x86::instruction& ins );

	bool located_callee ( builder& b, uint64_t direct, c_prototype& shape );

	bool located_uses ( builder& b, const x86::instruction& ins, uint32_t& mask );

	bool opaque_thunk ( const analysis::database& db, uint64_t address );

	bool cookie_check ( const base::list < x86::instruction >& list, int32_t index );

	bool transparent_call ( builder& b, const x86::instruction& ins );

	void annotate ( builder& b, const base::list < x86::instruction >& list, base::list < uint32_t >& uses, base::list < uint32_t >& defs );

	bool memory_value ( const builder& b, int32_t e, int32_t depth );

	uint32_t taken_homes ( const base::list < base::list < x86::instruction > >& listings );

	uint32_t useful_entry ( const builder& b, const base::list < base::list < x86::instruction > >& listings, const base::list < base::list < uint32_t > >& uses, const base::list < base::list < uint32_t > >& defs );

}