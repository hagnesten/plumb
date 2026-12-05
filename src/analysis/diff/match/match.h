#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "analysis/database/database.h"
#include "analysis/diff/features/features.h"

namespace analysis {

	enum class match_how : uint8_t {

		NONE,
		EXACT,
		NAME,
		STRUCTURE,
		CALLS,
		ORDER,
		SIMILAR,

	};

	struct program_match {

		base::list < int32_t > here_match;
		base::list < int32_t > there_match;
		base::list < float > score;
		base::list < match_how > how;
		int32_t same = 0;
		int32_t changed = 0;
		int32_t only_here = 0;
		int32_t only_there = 0;

	};

	struct keyed_slot {

		uint64_t key;
		int32_t index;

	};

	const wchar_t* match_how_word ( match_how how );

	void match_programs ( const database& here, const program_shape& here_shape, const database& there, const program_shape& there_shape, program_match& out );

	void pair_functions ( const program_shape& here_shape, const program_shape& there_shape, program_match& out, int32_t i, int32_t j, match_how how );

	int32_t pair_unique_keys ( base::list < keyed_slot >& left, base::list < keyed_slot >& right, const program_shape& here_shape, const program_shape& there_shape, program_match& out, match_how how );

	int32_t pair_through_calls ( const program_shape& here_shape, const program_shape& there_shape, program_match& out );

	int32_t pair_by_order ( const program_shape& here_shape, const program_shape& there_shape, program_match& out );

	int32_t pair_similar ( const program_shape& here_shape, const program_shape& there_shape, program_match& out );

	void count_states ( const program_shape& here_shape, const program_shape& there_shape, program_match& out );

}
