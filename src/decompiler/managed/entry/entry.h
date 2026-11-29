#pragma once

#include "decompiler/managed/printer/printer.h"
#include "analysis/database/database.h"

namespace decompiler::managed {

	constexpr uint64_t type_key_tag = 0xC5A1000000000000ull;

	uint64_t type_key ( int32_t type );

	int32_t key_type ( uint64_t key );

	bool run_method ( method_state& state );

	method_state* run_member ( const loader::clr::model& source, const loader::binary& file, int32_t method, decompiler::namer* names, bool& ok );

	void print_run_body ( method_state& state, text_sink& sink, bool ok );

	bool print_method_body ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink, decompiler::namer* names );

	void print_field_inits ( method_state& state, text_sink& sink );

	void print_member ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink, decompiler::namer* names, bool type_view );

	void decompile_method ( const loader::clr::model& source, const loader::binary& file, int32_t method, decompiler::namer* names, result& out );

	void decompile_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, decompiler::namer* names, result& out );

	void decompile_note ( result& out, const wchar_t* message, uint64_t address );

	bool decompile ( const analysis::database& db, uint64_t function, decompiler::namer* names, result& out );

}
