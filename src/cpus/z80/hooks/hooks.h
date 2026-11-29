#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::z80 {

	enum slot : int32_t {

		SLOT_A = 0,
		SLOT_IX = 7,
		SLOT_IY = 8,
		SLOT_BC = 9,
		SLOT_DE = 10,
		SLOT_HL = 11,

	};

	int32_t pair_slot ( const char* text );

	int32_t half_slot ( const char* text );

	bool inside ( const char* text, char* out, int32_t room );

	void through ( isa::tracked& state, int32_t pair, uint64_t step, isa::insight& out, int32_t to );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
