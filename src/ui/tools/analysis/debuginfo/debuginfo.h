#pragma once

#include "ui/core/app/app.h"

namespace ui {

	bool debug_elf_section ( const loader::binary& file, const char* wanted, uint64_t& offset, uint64_t& size );

	bool try_debug_file ( const wchar_t* path, loader::binary& out );

	bool find_debug_file ( const loader::binary& file, loader::binary& out, base::writer& found );

}
