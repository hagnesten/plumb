#pragma once

#include "isa/instruction/instruction.h"

namespace cpus::avr {

	bool two_words ( uint32_t word );

	bool skip_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

}
