#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::hexagon {

	const isa::description* sub_table ( int32_t group );

	bool sub_text ( const isa::description& table, uint32_t bits, uint64_t address, isa::instruction& ins, char* out, int32_t room );

	bool duplex ( isa::instruction& out );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	void extend ( isa::instruction& out, int64_t extension );

	bool take ( const char*& at, const char* text );

	int32_t take_register ( const char*& at );

	bool take_number ( const char*& at, int64_t& value );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

	const isa::description* variant ( const isa::description& cpu, uint8_t state );

	uint8_t advance ( const isa::description& cpu, const isa::instruction& ins, uint8_t state );

}