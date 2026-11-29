#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	constexpr uint32_t ranges_list_limit = 1u << 20;

	void add_range ( const context& state, const unit& owner, base::list < address_range >& out, uint64_t start, uint64_t end );

	void add_location ( const context& state, const unit& owner, base::list < ranged_location >& out, uint64_t start, uint64_t end, const uint8_t* expression, uint64_t length );

	bool list_offset ( const context& state, const unit& owner, part which, uint64_t base, uint64_t index, uint64_t& out );

	bool read_ranges ( const context& state, const unit& owner, const form_value& value, base::list < address_range >& out );

	bool read_locations ( const context& state, const unit& owner, const form_value& value, base::list < ranged_location >& out );

	bool code_ranges ( const context& state, const unit& owner, const die_view& view, uint64_t& start, uint64_t& end, base::list < address_range >& extra );

}
