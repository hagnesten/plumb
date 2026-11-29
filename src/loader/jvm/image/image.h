#pragma once

#include "loader/binary/binary.h"
#include "loader/jvm/classfile/classfile.h"

namespace loader::jvm {

	constexpr uint64_t image_base = 0x10000;

	bool main_method ( const model& source, int32_t index );

	void image_section_name ( const model& source, int32_t owner, wchar_t* out );

	bool parse ( binary& file );

	void add_strings ( binary& file );

	void release ( binary& file );

}
