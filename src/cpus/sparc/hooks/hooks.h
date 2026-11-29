#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::sparc {

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool second_operand ( const isa::tracked& state, uint32_t word, uint64_t& value );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
