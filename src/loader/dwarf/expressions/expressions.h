#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	location decode_location ( const context& state, const unit& owner, const uint8_t* at, uint64_t length );

	bool constant_operation ( cursor& c, uint8_t op, uint64_t& value );

}
