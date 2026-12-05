#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/wasm/stack/wasm_stack.h"
#include "wasm/instruction/instruction.h"

namespace decompiler {

	struct wasm_lift {

		builder* b = nullptr;
		const loader::wasm_image* image = nullptr;
		const wasm_heights* heights = nullptr;
		base::list < int32_t > stack;
		base::list < int32_t > locals;
		base::list < int32_t > slots;
		base::list < uint8_t > entry;
		base::list < uint8_t > temporary;
		int32_t block_first = 0;
		uint64_t now = 0;
		bool rough = false;

		int32_t emit ( stmt kind, int32_t left, int32_t right );

		int32_t fresh ( uint8_t size, uint8_t bits );

		int32_t slot_var ( int32_t slot, int32_t kind );

		int32_t read ( int32_t position );

		int32_t pop ( );

		void push ( int32_t e );

		void store_slot ( int32_t position );

		void flush ( );

		void settle ( );

		void spill ( int32_t var );

		int32_t temp ( int32_t e );

		int32_t truth ( int32_t e );

		int32_t intrinsic ( int32_t id, uint8_t size, uint8_t bits, const int32_t* list, int32_t count );

		int32_t address ( int32_t base, const wasm::operand& memarg );

		int32_t call ( const wasm::instruction& ins, int32_t results, int32_t pops );

		void copy ( int32_t base, int32_t arity );

		bool numeric ( const wasm::instruction& ins );

		bool generic ( const wasm::instruction& ins );

		bool step ( const wasm::instruction& ins );

		bool impure ( int32_t e, int32_t depth ) const;

		int32_t class_of ( int32_t e ) const;

	};

	struct wasm_data {

		builder* b = nullptr;
		const loader::wasm_image* image = nullptr;
		base::list < int64_t > values;
		base::list < uint64_t > places;
		base::list < int32_t > done;
		int32_t limit = 0;

		void gather ( int32_t pointer );

		int32_t global_at ( int64_t value ) const;

		bool string_at ( int64_t value, uint64_t& place ) const;

		int32_t walk ( int32_t e );

		int32_t value ( int32_t e );

		void apply ( );

	};

	wasm_value wasm_class_value ( int32_t kind );

	bool wasm_boolean ( const builder& b, int32_t e );

	void wasm_tidy_conditions ( builder& b );

	void wasm_drop_handlers ( builder& b );

	bool wasm_float_constant ( uint32_t code, const wasm::operand& item, builder& b, int32_t& out );

}