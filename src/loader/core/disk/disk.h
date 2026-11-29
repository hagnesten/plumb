#pragma once

#include "loader/core/symbols/symbols.h"
#include "loader/crash/splice/splice.h"

namespace loader {

	bool core_find_section ( const uint8_t* data, uint64_t size, const char* wanted, uint64_t& offset, uint64_t& length );

	bool core_disk_matches ( const crash_view& view, const crash_module& module, const binary& disk );

	bool core_disk_module ( binary& file, crash_module& module, base::list < crash_piece >& pieces, base::list < core_pending_symbol >& pending );

	void core_load_modules ( binary& file, crash_image& image );

}
