#pragma once

#include "loader/binary/binary.h"
#include "loader/symbols/symbols.h"

namespace loader {

	struct source_row {

		uint32_t rva = 0;
		uint32_t line = 0;
		int32_t file = -1;

	};

	struct line_table {

		base::list < source_row > rows;
		base::list < base::text > files;
		base::list < uint32_t > file_keys;
		base::text pdb;

	};

	bool named_stream ( const base::list < uint8_t >& info, const char* wanted, uint32_t& stream );

	int32_t add_source_file ( line_table& table, uint32_t key, const base::list < uint8_t >& names );

	void read_module_lines ( const base::list < uint8_t >& module, size_t from, size_t to, const base::list < uint32_t >& bases, const base::list < uint8_t >& names, line_table& out );

	bool read_pdb_lines ( const wchar_t* path, const uint8_t* guid, line_table& out );

	bool load_lines ( const binary& file, line_table& out );

	const source_row* find_source_row ( const line_table& table, uint32_t rva );

}
