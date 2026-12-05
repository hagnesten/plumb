#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::pic {

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

}