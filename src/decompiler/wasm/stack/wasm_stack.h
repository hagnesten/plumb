#pragma once

#include "base/list/list.h"
#include "loader/wasm/wasm.h"
#include "wasm/instruction/instruction.h"

namespace decompiler {

	struct wasm_value {

		uint8_t size = 4;
		uint8_t bits = 0;

	};

	struct wasm_shape {

		int32_t params = 0;
		int32_t results = 0;
		uint64_t param_at = 0;
		uint64_t result_at = 0;
		int64_t single = 0;
		int64_t single_heap = 0;

	};

	struct wasm_step {

		uint64_t address = 0;
		int32_t height = 0;
		int32_t base = -1;
		int32_t arity = 0;
		int32_t first_target = 0;
		int32_t target_count = 0;
		int32_t frame_base = 0;
		int32_t frame_results = 0;
		bool outermost = false;

	};

	struct wasm_level {

		wasm::role kind = wasm::role::BLOCK;
		int32_t base = 0;
		int32_t params = 0;
		int32_t results = 0;
		bool dead = false;

	};

	struct wasm_heights {

		base::list < wasm_step > steps;
		base::list < int32_t > bases;
		base::list < wasm_value > locals;
		int32_t params = 0;
		int32_t results = 0;
		wasm_value result;
		uint64_t body = 0;

	};

	wasm_value wasm_class ( int64_t code );

	int32_t wasm_class_index ( wasm_value value );

	bool wasm_type_shape ( const loader::wasm_image& image, uint32_t type, wasm_shape& out );

	bool wasm_block_shape ( const loader::wasm_image& image, const wasm::operand& block, wasm_shape& out );

	bool wasm_global_class ( const loader::wasm_image& image, uint32_t index, wasm_value& out );

	bool wasm_simd_arity ( const char* name, int32_t& pops );

	bool wasm_numeric_arity ( uint32_t code, int32_t& pops, int32_t& pushes );

	bool wasm_arity ( const loader::wasm_image& image, const wasm::instruction& ins, int32_t& pops, int32_t& pushes );

	int32_t wasm_label_arity ( const wasm_level& level );

	bool wasm_measure ( const loader::wasm_image& image, uint32_t function, wasm_heights& out );

	const wasm_step* wasm_step_at ( const wasm_heights& heights, uint64_t address );

	bool wasm_name_has ( const char* name, const char* part );

}
