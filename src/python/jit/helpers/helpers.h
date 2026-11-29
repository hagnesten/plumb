#pragma once

#include "base/types/types.h"
#include "python/interpreter/interpreter.h"

#ifndef PLUMB_JIT_ABI
#if defined ( __x86_64__ ) && !defined ( _WIN32 )
#define PLUMB_JIT_ABI __attribute__ ( ( ms_abi ) )
#else
#define PLUMB_JIT_ABI
#endif
#endif

namespace python {

	struct jit_context {

		interpreter* owner = nullptr;
		value* slots = nullptr;
		value* temps = nullptr;
		frame* at = nullptr;

	};

	struct jit_function {

		void* entry = nullptr;
		int32_t temps = 0;
		int32_t size = 0;

	};

	typedef int32_t ( PLUMB_JIT_ABI* jit_native ) ( jit_context* context );

	struct jit_offsets {

		int32_t steps = 0;
		int32_t limit = 0;
		int32_t line = 0;
		int32_t allocated = 0;
		int32_t threshold = 0;
		int32_t context_owner = 0;
		int32_t context_slots = 0;
		int32_t context_temps = 0;
		int32_t value_tag = 0;
		int32_t value_number = 0;
		int32_t object_type = 0;
		int32_t walk_mode = 0;
		int32_t walk_index = 0;
		int32_t walk_stop = 0;
		int32_t walk_step = 0;

	};

	constexpr int32_t jit_status_next = 0;

	constexpr int32_t jit_status_return = 1;

	constexpr int32_t jit_status_raise = 2;

	struct compiled_access {

		static jit_offsets offsets ( interpreter& owner );

		static bool enter ( interpreter& owner, frame& at, value& result );

		static const node& node_at ( interpreter& owner, int32_t index );

		static int32_t PLUMB_JIT_ABI evaluate ( jit_context* context, int32_t index, value* out );

		static int32_t PLUMB_JIT_ABI execute ( jit_context* context, int32_t index );

		static int32_t PLUMB_JIT_ABI binary ( jit_context* context, int32_t packed, value* left, value* right );

		static int32_t PLUMB_JIT_ABI inplace ( jit_context* context, int32_t packed, value* left, value* right );

		static int32_t PLUMB_JIT_ABI unary ( jit_context* context, int32_t packed, value* operand );

		static int32_t PLUMB_JIT_ABI truthy ( jit_context* context, value* item );

		static int32_t PLUMB_JIT_ABI compare ( jit_context* context, int32_t mark, value* left, value* right );

		static int32_t PLUMB_JIT_ABI copy ( jit_context* context, value* target, value* source );

		static int32_t PLUMB_JIT_ABI store ( jit_context* context, int32_t index, value* source );

		static int32_t PLUMB_JIT_ABI unbound ( jit_context* context, int32_t index );

		static int32_t PLUMB_JIT_ABI iterate ( jit_context* context, value* item );

		static int32_t PLUMB_JIT_ABI step ( jit_context* context, value* iterator, value* out );

		static int32_t PLUMB_JIT_ABI call ( jit_context* context, int32_t packed, int32_t target );

		static int32_t PLUMB_JIT_ABI call_method ( jit_context* context, int32_t index, int32_t first, int32_t target );

		static int32_t PLUMB_JIT_ABI set_return ( jit_context* context, value* source );

		static int32_t PLUMB_JIT_ABI overrun ( jit_context* context );

		static int32_t PLUMB_JIT_ABI collect ( jit_context* context );

	};

}
