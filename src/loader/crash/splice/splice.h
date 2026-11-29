#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	constexpr uint64_t crash_splice_limit = 4ull << 30;

	struct crash_range {

		uint64_t address = 0;
		uint64_t size = 0;

	};

	struct crash_piece {

		uint64_t address = 0;
		base::list < uint8_t > bytes;
		wchar_t name [ 32 ] = { };
		kind type = kind::DATA;
		bool read = true;
		bool write = false;
		bool execute = false;

	};

	void crash_gaps ( const binary& file, uint64_t address, uint64_t size, base::list < crash_range >& out );

	bool crash_splice ( binary& file, base::list < crash_piece >& pieces );

	void crash_trim_empty ( binary& file, uint64_t address, uint64_t size );

	bool crash_module_file ( const binary& file, const crash_module& module, base::writer& out );

	void crash_add_symbol ( binary& file, const wchar_t* name, uint64_t address, bool code );

	bool crash_code_at ( const binary& file, uint64_t address );

	void crash_unique_functions ( binary& file );

}
