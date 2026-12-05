#pragma once

#include "loader/lines/table/table.h"
#include "base/writer/writer.h"

namespace ui {

	struct module_lines {

		base::text path;
		uint64_t base = 0;
		uint64_t size = 0;
		loader::line_table table;
		bool found = false;

	};

	struct source_text {

		base::text path;
		base::list < base::text > lines;
		bool found = false;

	};

	struct source_spot {

		base::text file;
		base::text module;
		uint32_t line = 0;
		uint64_t offset = 0;
		bool found = false;

	};

	void split_source ( const base::list < char >& bytes, base::list < base::text >& out );

	const wchar_t* path_leaf ( const wchar_t* path );

}
