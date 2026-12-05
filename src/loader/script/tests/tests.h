#pragma once

#include "loader/crash/testing/testing.h"
#include "loader/script/model/model.h"
#include "bytecode/instruction/instruction.h"

namespace loader {

	int32_t script_function_named ( const script_image& image, const wchar_t* name );

	bool script_lua_line ( const script_image& image, const uint8_t* data, uint64_t size, uint64_t address, const char* name, const wchar_t* text, bytecode::instruction& out );

	int32_t script_self_test ( wchar_t* report, int32_t room );

}