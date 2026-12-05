#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::s390x {

	bool relative_letter ( const isa::instruction& ins, char& letter );

	uint64_t relative_target ( const isa::instruction& ins, char letter );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool switch_step ( const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}