#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::tricore {

	const char* core_register_name ( int64_t address );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	int32_t take_register ( const char*& at );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}