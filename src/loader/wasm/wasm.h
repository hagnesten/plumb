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
		uint64_t fields = 0;
		uint32_t field_count = 0;
		uint32_t super = 0xFFFFFFFFu;
		uint32_t group = 0;
		uint32_t group_size = 0;
		uint8_t form = 0x60;
		bool final = true;
		bool declared_sub = false;

	};

	struct wasm_name_group {

		uint32_t owner = 0;
		base::list < base::text > names;

	};

	struct wasm_label {

		uint64_t address = 0;
		base::text name;

	};

	struct wasm_label_name {

		uint32_t function = 0;
		uint32_t label = 0;
		base::text name;

	};

	struct wasm_hint {

		uint64_t address = 0;
		uint32_t function = 0;
		uint32_t offset = 0;
		bool likely = false;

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
		base::list < base::text > type_names;
		base::list < base::text > table_names;
		base::list < base::text > memory_names;
		base::list < base::text > elem_names;
		base::list < base::text > data_names;
		base::list < base::text > tag_names;
		base::list < base::text > strings;
		base::list < wasm_name_group > local_names;
		base::list < wasm_name_group > field_names;
		base::list < wasm_label > labels;
		base::list < wasm_hint > hints;
		base::list < int64_t > global_values;
		base::list < uint8_t > global_known;
		base::list < uint64_t > global_types;
		base::list < uint32_t > tag_types;
		base::list < uint64_t > type_addresses;
		base::list < uint64_t > table_addresses;
		base::list < uint64_t > memory_addresses;
		base::list < uint64_t > tag_addresses;
		base::list < uint64_t > elem_addresses;
		base::text module_name;
		uint32_t imported_tables = 0;
		uint32_t imported_memories = 0;
		uint32_t imported_tags = 0;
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

	extern const wchar_t* const wasm_section_names [ 15 ];

	void wasm_set_name ( section& item, const wchar_t* text );

	void wasm_put_names ( wasm_reader& r, uint64_t end, base::list < base::text >& out );

	void wasm_put_groups ( wasm_reader& r, uint64_t end, base::list < wasm_name_group >& out );

	void wasm_put_labels ( wasm_reader& r, uint64_t end, base::list < wasm_label_name >& out );

	void wasm_read_names ( wasm_image& image, wasm_reader& r, uint64_t end, base::list < wasm_label_name >& labels );

	void wasm_read_hints ( wasm_image& image, wasm_reader& r, uint64_t end );

	void wasm_read_types ( wasm_image& image, wasm_reader& r, uint64_t end );

	bool wasm_read_composite ( wasm_reader& r, wasm_type& shape );

	void wasm_place_labels ( wasm_image& image, const base::list < wasm_label_name >& pending );

	void wasm_place_hints ( wasm_image& image );

	bool wasm_evaluate ( const wasm_image& image, const uint8_t* data, uint64_t size, uint64_t at, int64_t& value );

	void wasm_fallback_name ( base::list < base::text >& names, uint32_t index, const base::text& field );

	void wasm_add_labels ( binary& file, const base::list < uint64_t >& addresses, const base::list < base::text >& names );

	const base::text* wasm_group_name ( const base::list < wasm_name_group >& groups, uint32_t owner, uint32_t index );

	const wasm_label* wasm_label_at ( const wasm_image& image, uint64_t address );

	int32_t wasm_hint_at ( const wasm_image& image, uint64_t address );

	bool wasm_parse ( binary& file );

	void wasm_release ( binary& file );

	bool wasm_name ( const void* context, wasm::kind type, uint32_t index, uint64_t scope, wchar_t* out, int32_t room );

	uint64_t wasm_function_address ( const wasm_image& image, uint32_t index );

	uint32_t wasm_function_type ( const wasm_image& image, uint32_t index );

	int32_t wasm_function_at ( const wasm_image& image, uint64_t address );

	void wasm_signature ( const wasm_image& image, uint32_t type, base::writer& out, uint32_t function = 0xFFFFFFFFu );

	const wchar_t* wasm_section_name ( uint8_t id );

}
