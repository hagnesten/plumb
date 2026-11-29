#pragma once

#include "isa/description/description.h"
#include "loader/binary/binary.h"

namespace cpus {

	const isa::description* described ( loader::machine arch );

	const isa::description* m68k_model ( const loader::binary& file );

	const isa::description* described_for ( const loader::binary& file );

}
