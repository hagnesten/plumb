#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	int32_t fixed_form_size ( uint32_t form, uint16_t& addresses, uint16_t& offsets, uint16_t& ref_addrs );

	int32_t load_table ( context& state, uint64_t offset );

	int32_t find_abbrev ( const context& state, int32_t table, uint64_t code );

	uint64_t skip_size ( const abbrev& item, const unit_shape& shape );

}
