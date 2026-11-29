#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::m6502 {

	enum mode_state : uint8_t {

		WIDE_ACCUMULATOR = 1,
		WIDE_REGISTERS = 2,
		SAVED = 16,

	};

	const isa::description* variant ( const isa::description& cpu, uint8_t state );

	uint8_t advance ( const isa::description& cpu, const isa::instruction& ins, uint8_t state );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool pointer_jump ( const isa::tracked& state, uint64_t address, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
