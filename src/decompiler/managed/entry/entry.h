#pragma once

#include "decompiler/managed/printer/printer.h"
#include "analysis/database/database.h"

namespace decompiler::managed {

	constexpr uint64_t type_key_tag = 0xC5A1000000000000ull;

	uint64_t type_key ( int32_t type );

	int32_t key_type ( uint64_t key );

	bool run_method ( method_state& state );

	bool print_method_body ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink );

	void decompile_method ( const loader::clr::model& source, const loader::binary& file, int32_t method, result& out );

	void decompile_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, result& out );

	void decompile_note ( result& out, const wchar_t* message, uint64_t address );

	bool decompile ( const analysis::database& db, uint64_t function, result& out );

}
