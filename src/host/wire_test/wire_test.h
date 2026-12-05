#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "debugger/target/modules/modules.h"

namespace host {

	uint64_t file_entry ( const wchar_t* path, bool& wide );

	uint64_t elf_symbol_rva ( const wchar_t* path, const char* name );

	void place_address ( const base::list < debugger::module_info >& modules, uint64_t address, base::writer& out );

	bool wire_test_mode ( );

}