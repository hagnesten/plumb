#pragma once

#include "isa/printer/printer.h"

namespace cpus::i8051 {

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	void put_direct ( isa::text_line& out, uint32_t address );

	void put_bit ( isa::text_line& out, uint32_t address );

}
