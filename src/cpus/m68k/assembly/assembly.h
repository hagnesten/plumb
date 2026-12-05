#pragma once

#include "isa/assembler/assembler.h"

namespace cpus::m68k {

	bool register_mask ( const char* text, int32_t length, uint32_t& mask );

	struct index_spec {

		int32_t reg = -1;
		bool wide = false;
		int32_t scale = 0;

	};

	struct complex_ea {

		int32_t mode = 0;
		int32_t reg = 0;
		uint8_t words [ 12 ] = { };
		int32_t length = 0;

	};

	bool parse_index ( const char* text, int32_t length, index_spec& out );

	bool parse_number ( const char* text, int32_t length, int64_t& value );

	bool encode_complex ( const char* text, int32_t length, complex_ea& out );

	bool find_complex ( const char* text, int32_t& start, int32_t& length );

	bool complex_assemble ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out );

	bool special_assemble ( const isa::description& cpu, const char* text, uint64_t address, isa::assembled& out );

}