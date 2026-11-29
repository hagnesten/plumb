#pragma once

#include "loader/clr/metadata/metadata.h"
#include "platform/threads/threads.h"

namespace loader::clr {

	struct debug_local {

		uint32_t method = 0;
		uint32_t slot = 0;
		int32_t name = 0;

	};

	struct debug_names {

		base::list < char > text;
		base::list < debug_local > locals;
		bool portable = false;
		bool embedded = false;

	};

	struct portable_tables {

		uint32_t rows [ 64 ] = { };
		uint64_t offsets [ 64 ] = { };
		uint32_t row_sizes [ 64 ] = { };
		uint8_t heap_sizes = 0;
		uint64_t strings = 0;
		uint32_t strings_size = 0;

	};

	extern platform::lock debug_guard;

	void release_debug ( const model& source );

	const debug_names* debug_of ( const model& source );

	const char* local_debug_name ( const model& source, int32_t method, int32_t slot );

	bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out );

	bool embedded_pdb ( const binary& file, base::list < uint8_t >& out );

	uint32_t pdb_read16 ( const uint8_t* data, uint64_t size, uint64_t at );

	uint32_t pdb_read32 ( const uint8_t* data, uint64_t size, uint64_t at );

	uint32_t pdb_cell ( const uint8_t* data, uint64_t size, uint64_t at, uint32_t width );

	int32_t add_debug_text ( debug_names& out, const char* text, uint64_t limit );

	bool read_portable ( const binary& file, const uint8_t* data, uint64_t size, debug_names& out );

	bool read_windows_managed ( const binary& file, const uint8_t* data, uint64_t size, debug_names& out );

	bool load_debug_names ( const model& source, debug_names& out );

}
