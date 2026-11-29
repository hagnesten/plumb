#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::avr {

	bool two_words ( uint32_t word );

	bool pointer_value ( const isa::tracked& state, int32_t low, uint64_t& value );

	void step_pointer ( isa::tracked& state, int32_t low, int64_t step );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

	bool skip_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

}
