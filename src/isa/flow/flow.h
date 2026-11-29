#pragma once

#include "isa/instruction/instruction.h"

namespace isa {

	void locate_target ( instruction& ins );

	bool data_reference ( const instruction& ins, uint64_t& address );

	bool wide_value ( const instruction& ins, uint64_t& value );

	bool ends_flow ( const instruction& ins );

}
