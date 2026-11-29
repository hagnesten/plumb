#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	void index_units ( context& state );

	void scan_part ( context& state, part which );

	bool read_header ( context& state, part which, cursor& c, unit& out, uint64_t& next );

	bool index_dies ( context& state, unit& owner );

	void setup_unit ( context& state, unit& owner );

	bool c_language ( uint32_t language );

}
