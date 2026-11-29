#pragma once

#include "loader/crash/view/view.h"
#include "loader/crash/image/image.h"

namespace loader {

	struct core_dynamic {

		uint64_t bias = 0;
		uint64_t symbols = 0;
		uint64_t strings = 0;
		uint64_t string_size = 0;
		uint64_t entry_size = 0;
		uint64_t hash = 0;
		uint64_t gnu_hash = 0;
		uint64_t eh_frame_header = 0;
		uint16_t type = 0;
		bool found = false;

	};

	struct core_pending_symbol {

		base::text name;
		uint64_t address = 0;
		bool code = false;

	};

	bool core_module_layout ( const crash_view& view, const crash_module& module, bool wide, core_dynamic& out );

	uint64_t core_relocated ( const crash_module& module, const core_dynamic& layout, uint64_t pointer );

	uint64_t core_symbol_total ( const crash_view& view, const core_dynamic& layout, bool wide );

	int32_t core_memory_symbols ( binary& file, crash_module& module );

	void core_add_pending ( binary& file, const base::list < core_pending_symbol >& pending );

}
