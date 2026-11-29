#pragma once

#include "loader/binary/binary.h"
#include "wasm/instruction/instruction.h"

namespace loader {

	struct wasm_function {

		uint64_t start = 0;
		uint64_t body = 0;
		uint64_t end = 0;
		uint32_t index = 0;
		uint32_t type = 0;

	};

	struct wasm_type {

		uint64_t params = 0;
		uint64_t results = 0;
		uint32_t param_count = 0;
		uint32_t result_count = 0;

	};

	struct wasm_segment {

		uint64_t file = 0;
		uint64_t size = 0;
		uint64_t memory = 0;
		bool active = false;

	};

	struct wasm_element {

		uint64_t address = 0;
		uint32_t function = 0;

	};

	struct wasm_image {

		uint32_t imported_functions = 0;
		uint32_t imported_globals = 0;
		uint64_t code_start = 0;
		uint64_t code_end = 0;
		uint64_t start_function = ~0ull;
		base::list < wasm_function > functions;
		base::list < uint64_t > import_slots;
		base::list < uint32_t > import_types;
		base::list < uint64_t > global_addresses;
		base::list < base::text > function_names;
		base::list < base::text > global_names;
		base::list < wasm_type > types;
		base::list < wasm_segment > segments;
		base::list < wasm_element > elements;
		const uint8_t* data = nullptr;
		uint64_t size = 0;

	};

	struct wasm_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		bool failed = false;

		uint32_t u32 ( );
		uint64_t u64 ( );
		int64_t s64 ( );
		uint8_t byte ( );
		bool name ( base::text& out );
		void skip_limits ( );
		void skip_value ( );
		bool skip_expression ( uint64_t* constant );

	};

	extern const wchar_t* const wasm_section_names [ 14 ];

	void wasm_set_name ( section& item, const wchar_t* text );

	void wasm_put_names ( wasm_reader& r, uint64_t end, base::list < base::text >& out );

	void wasm_read_names ( wasm_image& image, wasm_reader& r, uint64_t end );

	bool wasm_parse ( binary& file );

	void wasm_release ( binary& file );

	bool wasm_name ( const void* context, wasm::kind type, uint32_t index, wchar_t* out, int32_t room );

	uint64_t wasm_function_address ( const wasm_image& image, uint32_t index );

	uint32_t wasm_function_type ( const wasm_image& image, uint32_t index );

	int32_t wasm_function_at ( const wasm_image& image, uint64_t address );

	void wasm_signature ( const wasm_image& image, uint32_t type, base::writer& out );

	const wchar_t* wasm_section_name ( uint8_t id );

}
