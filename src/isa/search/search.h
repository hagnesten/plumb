#pragma once

#include "isa/assembler/assembler.h"

namespace isa {

	constexpr int32_t shape_numbers = 8;

	struct text_shape {

		uint64_t hash = 0;
		uint64_t loose = 0;
		int64_t numbers [ shape_numbers ] = { };
		int32_t count = 0;
		bool broken = false;
		char text [ 128 ] = { };
		int32_t length = 0;

	};

	struct shape_row {

		uint64_t hash = 0;
		uint32_t unit = 0;

	};

	struct shape_index {

		const description* cpu = nullptr;
		shape_row* rows = nullptr;
		int32_t count = 0;

	};

	struct shape_cache {

		platform::lock guard;
		shape_index items [ 32 ] = { };
		int32_t count = 0;

	};

	void make_shape ( const char* text, text_shape& out );

	void make_shape_wide ( const wchar_t* text, text_shape& out );

	const shape_index* shape_index_for ( const description& cpu );

	bool shape_decode ( const description& cpu, const uint8_t* bytes, int32_t size, uint64_t address, instruction& ins, text_shape& shape );

	bool solve_extension ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want );

	int32_t shape_prefix ( const text_shape& one, const text_shape& two );

	bool shape_by_units ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want, const int32_t* shaping, int32_t count );

	bool solve_numbers ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want );

	bool spread_numbers ( const description& cpu, uint8_t* bytes, int32_t first, int32_t bits, const text_shape& want, const text_shape& origin, const int64_t ( *effect ) [ shape_numbers ], const bool* usable, int64_t adjust );

	bool assemble_search ( const description& cpu, const char* text, uint64_t address, assembled& out );

	void normal_text ( const char* text, char* out, int32_t room );

}