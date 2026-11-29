#pragma once

#include "isa/instruction/instruction.h"

namespace isa {

	struct placeholder {

		char style = 0;
		char letter = 0;
		int32_t scale = 1;
		int32_t variant = 0;
		uint64_t merge = 0;
		int32_t start = 0;
		int32_t end = 0;

	};

	bool table_style ( char style );

	bool label_style ( char style );

	bool known_style ( char style );

	bool scan_placeholder ( const char* text, int32_t at, placeholder& out );

	bool evaluate ( const instruction& ins, const placeholder& item, int64_t& value );

	int32_t operand_count ( const instruction& ins );

	bool operand_span ( const instruction& ins, int32_t index, int32_t& start, int32_t& end );

	bool names_valid ( const description& cpu, const instruction& ins, const char* text );

	bool render_name ( const description& cpu, instruction& ins, const char* text );

	bool first_placeholder ( const instruction& ins, const char* styles, int32_t from, int32_t to, placeholder& out );

}
