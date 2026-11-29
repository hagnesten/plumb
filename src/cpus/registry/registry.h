#pragma once

#include "isa/description/description.h"
#include "loader/binary/binary.h"

namespace cpus {

	const isa::description* described ( loader::machine arch );

}
