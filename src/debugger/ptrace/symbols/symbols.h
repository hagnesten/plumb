#pragma once

#include "debugger/target/modules/modules.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace debugger::trace {

	struct named_spot {

		uint64_t rva = 0;
		base::text name;

	};

	struct module_names {

		base::text path;
		uint64_t base = 0;
		base::list < named_spot > spots;

	};

	extern base::list < module_names > name_cache;

	const module_names& names_for ( const module_info& owner );

	const named_spot* spot_at ( const module_names& names, uint64_t rva );

}