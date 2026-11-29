#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::i8051 {

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	void put_direct ( isa::text_line& out, uint32_t address );

	void put_bit ( isa::text_line& out, uint32_t address );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
