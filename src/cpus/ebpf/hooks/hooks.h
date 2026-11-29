#pragma once

#include "isa/instruction/instruction.h"

namespace cpus::ebpf {

	bool function_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool classic_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

}
