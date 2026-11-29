#pragma once

#include "loader/binary/binary.h"
#include "loader/wasm/wasm.h"
#include "wasm/printer/printer.h"

namespace loader {

	struct wasm_text_state {

		const binary* file = nullptr;
		const wasm_image* image = nullptr;
		wasm_reader r;
		uint32_t tables = 0;
		uint32_t memories = 0;
		uint32_t globals = 0;
		uint32_t tags = 0;
		uint32_t elems = 0;
		uint32_t datas = 0;

	};

	void wasm_text_put ( base::writer& line, wasm::kind type, uint32_t index, const wasm_image& image );

	void wasm_text_value ( wasm_text_state& state, base::writer& line );

	void wasm_text_limits ( wasm_text_state& state, base::writer& line );

	void wasm_text_expression ( wasm_text_state& state, base::writer& line );

	void wasm_text_types ( wasm_text_state& state, uint64_t end, base::list < base::text >& out );

	void wasm_text_imports ( wasm_text_state& state, uint64_t end, base::list < base::text >& out );

	void wasm_text_section ( wasm_text_state& state, uint8_t id, uint64_t end, base::list < base::text >& out );

	void wasm_text_elements ( wasm_text_state& state, uint64_t end, base::list < base::text >& out );

	void wasm_text_data ( wasm_text_state& state, uint64_t end, base::list < base::text >& out );

	void wasm_module_text ( const binary& file, base::list < base::text >& out );

}
