#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	struct path_piece {

		const uint8_t* text = nullptr;
		uint64_t length = 0;

	};

	struct line_header {

		uint64_t offset = 0;
		uint64_t end = 0;
		uint64_t program = 0;
		uint16_t version = 0;
		uint8_t offset_size = 4;
		uint8_t address_size = 0;
		uint8_t minimum_length = 1;
		uint8_t maximum_operations = 1;
		bool default_stmt = true;
		int8_t line_base = 0;
		uint8_t line_range = 1;
		uint8_t opcode_base = 1;
		uint8_t standard_lengths [ 256 ] = { };

	};

	struct line_state {

		uint64_t address = 0;
		uint32_t operation = 0;
		uint64_t file = 1;
		uint64_t line = 1;
		uint64_t column = 0;
		bool is_stmt = true;

	};

	void read_lines ( context& state, unit& owner );

	bool read_line_header ( context& state, const unit& owner, cursor& c, line_header& out, base::list < path_piece >& directories, base::list < path_piece >& names, base::list < uint64_t >& name_dirs );

	void run_line_program ( context& state, unit& owner, const line_header& header, cursor& c, const base::list < path_piece >& directories );

	int32_t intern_path ( context& state, const unit& owner, const path_piece& directory, const path_piece& name );

	bool absolute_path ( const uint8_t* text, uint64_t length );

	int32_t unit_file ( const context& state, const unit& owner, uint64_t index );

}
