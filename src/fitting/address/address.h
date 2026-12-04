#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "gauge/source/source.h"

namespace fitting {

	struct address_reader {

		const wchar_t* at = nullptr;
		const gauge::source* from = nullptr;
		const base::list < gauge::module_span >* modules = nullptr;
		bool failed = false;

	};

	bool evaluate_address ( const wchar_t* text, const gauge::source& from, const base::list < gauge::module_span >& modules, uint64_t& out );

	uint64_t address_sum ( address_reader& reader );

	uint64_t address_term ( address_reader& reader );

}
