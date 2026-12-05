#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"

namespace analysis {

	constexpr int32_t mix_buckets = 32;

	struct function_shape {

		uint64_t exact = 0;
		uint32_t instructions = 0;
		uint32_t blocks = 0;
		uint32_t calls = 0;
		uint32_t returns = 0;
		uint32_t mix [ mix_buckets ] = { };

	};

	struct program_shape {

		base::list < function_shape > shapes;
		base::list < base::list < int32_t > > callees;
		base::list < base::list < int32_t > > callers;

	};

	uint32_t mnemonic_bucket ( const char* text );

	void describe_function ( const database& db, int32_t index, function_shape& out );

	void describe_program ( const database& db, program_shape& out );

	double shape_similarity ( const function_shape& a, const function_shape& b );

	uint64_t structure_key ( const function_shape& item );

}
