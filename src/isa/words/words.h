#pragma once

#include "isa/instruction/instruction.h"

namespace isa {

	int32_t instruction_text ( const instruction& ins, char* out, int32_t room );

	bool take_text ( const char*& at, const char* text );

	bool take_value ( const char*& at, int64_t& value );

	int32_t take_reg ( const char*& at, const char* prefix, int32_t count );

}