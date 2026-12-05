#pragma once

#include "isa/instruction/instruction.h"
#include "isa/operands/operands.h"

namespace isa {

	constexpr int32_t assembly_checks = 8;

	struct assembly_check {

		placeholder item;
		int64_t value = 0;
		bool primary = false;

	};

	struct assembly_state {

		const description* cpu = nullptr;
		const compiled_entry* form = nullptr;
		int32_t row = -1;
		uint64_t address = 0;
		uint64_t next = 0;
		int64_t values [ entry_fields ] = { };
		bool bound [ entry_fields ] = { };
		bool soft [ entry_fields ] = { };
		assembly_check checks [ assembly_checks ] = { };
		int32_t check_count = 0;
		int32_t depth = 0;

	};

	struct assembled {

		uint8_t bytes [ entry_units * 4 ] = { };
		int32_t length = 0;
		int32_t row = -1;

	};

	char fold_char ( char c );

	int32_t skip_spaces ( const char* text, int32_t at );

	bool parse_assembly_number ( const char* text, int32_t& at, int64_t& value );

	int32_t form_slot ( const compiled_entry& form, char letter );

	bool bind_field ( assembly_state& state, char letter, int64_t raw );

	bool bind_placeholder ( assembly_state& state, const placeholder& item, int64_t value );

	bool word_char ( char c );

	void probe_instruction ( const assembly_state& state, instruction& out );

	int32_t render_probe ( const assembly_state& state, const placeholder& item, int64_t raw, char* out, int32_t room );

	bool match_hooked ( assembly_state& state, const placeholder& item, const char* pattern, const char* text, int32_t ti );

	bool match_template ( assembly_state& state, const char* pattern, int32_t pi, const char* text, int32_t ti );

	bool check_value ( const instruction& ins, const assembly_check& check, int64_t& value );

	int64_t wrap_delta ( const description& cpu, int64_t delta );

	void set_unit_bit ( uint32_t* units, int32_t unit, int32_t bit, bool on );

	void place_field ( const description& cpu, const compiled_entry& form, int32_t slot, uint64_t value, uint32_t* units );

	void write_units ( const description& cpu, const uint32_t* units, int32_t count, uint8_t* out );

	bool verify_assembly ( const assembly_state& state, int32_t row, const uint32_t* units, assembled& out );

	bool solve_targets ( assembly_state& state, int32_t row, uint32_t* units, assembled& out );

	bool assemble_entry ( const description& cpu, int32_t row, const char* text, uint64_t address, assembled& out );

	bool assemble ( const description& cpu, const char* text, uint64_t address, assembled& out );

	int32_t text_numbers ( const char* text, int64_t* out, int32_t room );

	bool numbers_agree ( const description& cpu, const char* text, uint64_t address, const assembled& made );

}