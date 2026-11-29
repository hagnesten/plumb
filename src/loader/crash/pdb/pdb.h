#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	struct crash_debug_state {

		base::text path;
		base::text symbol_file;
		uint8_t guid [ 16 ] = { };
		uint32_t age = 0;
		uint64_t base = 0;
		bool known = false;

	};

	void crash_save_debug ( const binary& file, crash_debug_state& out );

	void crash_restore_debug ( binary& file, const crash_debug_state& state );

	int32_t crash_module_pdbs ( binary& file, base::writer& report );

}
