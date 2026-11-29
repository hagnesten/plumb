#pragma once

#include "isa/instruction/instruction.h"

namespace isa {

	bool prepare ( const description& cpu );

	bool compile ( const description& cpu, compiled& out );

	bool compile_entry ( const description& cpu, const entry& item, compiled_entry& out );

	bool check_template ( const description& cpu, const entry& item, const compiled_entry& form, const char* text, int32_t room );

	bool in_bucket ( const description& cpu, const compiled_entry& form, uint32_t bucket );

	int64_t gather ( const description& cpu, const compiled_entry& form, int32_t slot, const uint32_t* units );

	bool try_entry ( const description& cpu, int32_t index, const uint32_t* units, int32_t available, const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

	bool decode ( const description& cpu, const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

}
