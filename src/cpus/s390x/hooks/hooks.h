#pragma once

#include "isa/tracking/tracking.h"
#include "isa/assembler/assembler.h"

namespace cpus::s390x {

	bool relative_letter ( const isa::instruction& ins, char& letter );

	uint64_t relative_target ( const isa::instruction& ins, char letter );

	char relative_letter_for ( const isa::instruction& ins, int64_t value );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	bool print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool switch_step ( const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

	int32_t split_operands ( const char* text, int32_t* starts, int32_t* ends, int32_t room );

	int32_t named_register ( const char* text, int32_t length, char prefix, int32_t& at );

	bool bind_special ( isa::assembly_state& state, const isa::placeholder& item, const char* text, int32_t length );

	bool bind_address ( isa::assembly_state& state, const isa::placeholder& item, const char* text, int32_t length );

	bool special ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out );

}