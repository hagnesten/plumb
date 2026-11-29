#pragma once

#include "loader/binary/binary.h"
#include "loader/dwarf/model/model.h"
#include "loader/dwarf/sections/sections.h"

namespace loader::dwarf {

	bool parse ( const input* sections, int32_t count, bool big, int32_t address_size, result& out, const options& settings = options ( ) );

	bool parse ( const loader::binary& file, result& out, const options& settings = options ( ) );

	bool has_dwarf ( const loader::binary& file );

}
