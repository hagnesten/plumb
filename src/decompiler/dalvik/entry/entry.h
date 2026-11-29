#pragma once

#include "decompiler/output/output.h"
#include "analysis/database/database.h"

namespace loader {

	struct dex_image;

}

namespace decompiler::dalvik {

	constexpr uint64_t class_key_tag = 0xDE80000000000000ull;

	uint64_t class_key ( uint32_t part, uint32_t def );

	bool key_class ( uint64_t key, uint32_t& part, uint32_t& def );

	void decompile_note ( result& out, const wchar_t* message, uint64_t address );

	void decompile_method ( const loader::dex_image& image, const loader::binary& file, int32_t method, result& out );

	void decompile_class ( const loader::dex_image& image, const loader::binary& file, uint32_t part, uint32_t def, result& out );

	bool decompile ( const analysis::database& db, uint64_t function, result& out );

}
