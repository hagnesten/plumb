#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::ebpf {

	bool function_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool classic_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	size_t big_normalize ( const isa::description& cpu, const uint8_t* bytes, size_t size, uint8_t* out, size_t room );
}
