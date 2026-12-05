#pragma once

#include "idc/jit/emit/emit.h"
#include "idc/jit/bridge/bridge.h"
#include "idc/tree/tree.h"

namespace idc {

	struct jit_loop_marks {

		int32_t exit = -1;
		int32_t again = -1;

	};

	struct jit_function_compiler {

		engine& owner;
		emitter out;
		base::list < jit_loop_marks > loops;
		int32_t raise_mark = -1;
		int32_t done_mark = -1;
		int32_t off_steps = 0;
		int32_t off_limit = 0;

		explicit jit_function_compiler ( engine& target );

		bool build ( int32_t body );

		const node& at ( int32_t index ) const;

		int32_t slot_type ( int32_t slot ) const;

		int32_t slot_number ( int32_t slot ) const;

		void reload ( );

		void call_with ( const void* target, int32_t first, int32_t second, bool two );

		void helper_execute ( int32_t index );

		void helper_evaluate ( int32_t index );

		void tick ( int32_t loop );

		bool native ( int32_t index ) const;

		bool arithmetic ( symbol mark ) const;

		void operate ( symbol mark );

		void expression ( int32_t index, int32_t bail );

		bool assignable ( int32_t index ) const;

		void assign ( int32_t index, int32_t bail );

		void expression_statement ( int32_t index );

		void condition ( int32_t test, int32_t report, int32_t false_mark );

		void statement ( int32_t index );

	};

	constexpr int32_t jit_value_size = static_cast < int32_t > ( sizeof ( value ) );

	constexpr int32_t jit_type_offset = static_cast < int32_t > ( __builtin_offsetof ( value, type ) );

	constexpr int32_t jit_number_offset = static_cast < int32_t > ( __builtin_offsetof ( value, number ) );

}