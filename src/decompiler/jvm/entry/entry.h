#pragma once

#include "decompiler/output/output.h"
#include "analysis/database/database.h"

namespace loader::jvm {

	class model;

}

namespace decompiler::jvm {

	constexpr uint64_t class_key_tag = 0xC1A5000000000000ull;

	uint64_t class_key ( int32_t owner );

	int32_t key_class ( uint64_t key );

	void decompile_note ( result& out, const wchar_t* message, uint64_t address );

	void decompile_method ( const loader::jvm::model& source, const loader::binary& file, int32_t method, result& out );

	void decompile_class ( const loader::jvm::model& source, const loader::binary& file, int32_t owner, result& out );

	bool decompile ( const analysis::database& db, uint64_t function, result& out );

}
