#pragma once

#include "base/types/types.h"
#include "platform/threads/threads.h"

namespace isa {

	enum class flow : uint8_t {

		NONE,
		JUMP,
		BRANCH,
		CALL,
		RETURN,
		STOP,

	};

	enum entry_flag : uint8_t {

		CONDITIONAL = 1,
		HOOKED = 2,
		WRITES = 4,
		DELAY_ONE = 8,
		DELAY_TWO = 16,

	};

	struct entry {

		const char* pattern = nullptr;
		const char* name = nullptr;
		const char* syntax = nullptr;
		flow control = flow::NONE;
		uint8_t flags = 0;
		uint16_t need = 0;
		uint16_t deny = 0;

	};

	struct name_table {

		const char* const* names = nullptr;
		int32_t count = 0;

	};

	struct instruction;

	struct description;

	struct text_line;

	struct tracked;

	struct insight;

	typedef bool ( *decode_hook ) ( const description& cpu, instruction& out, const uint8_t* bytes, size_t size );

	typedef bool ( *print_hook ) ( const description& cpu, const instruction& ins, int32_t variant, int64_t value, text_line& out );

	typedef size_t ( *normalize_hook ) ( const description& cpu, const uint8_t* bytes, size_t size, uint8_t* out, size_t room );

	typedef void ( *track_hook ) ( const description& cpu, const instruction& ins, tracked& state, insight& out );

	typedef bool ( *open_hook ) ( const description& cpu, const uint8_t* bytes, size_t size );

	typedef const description* ( *variant_hook ) ( const description& cpu, uint8_t state );

	typedef uint8_t ( *state_hook ) ( const description& cpu, const instruction& ins, uint8_t state );

	struct assembled;

	typedef bool ( *assemble_hook ) ( const description& cpu, const char* text, uint64_t address, assembled& out );

	constexpr int32_t entry_units = 4;

	constexpr int32_t entry_fields = 8;

	struct compiled_entry {

		uint32_t mask [ entry_units ] = { };
		uint32_t match [ entry_units ] = { };
		uint32_t bits [ entry_fields ] [ entry_units ] = { };
		char letters [ entry_fields ] = { };
		uint8_t widths [ entry_fields ] = { };
		uint8_t units = 0;
		uint8_t field_count = 0;

	};

	struct compiled {

		platform::lock guard;
		compiled_entry* entries = nullptr;
		uint16_t* items = nullptr;
		uint32_t starts [ 257 ] = { };
		int32_t state = 0;
		int32_t broken = -1;

	};

	struct description {

		const char* name = nullptr;
		const char* title = nullptr;
		const entry* entries = nullptr;
		int32_t count = 0;
		const name_table* tables = nullptr;
		int32_t table_count = 0;
		compiled* cache = nullptr;
		decode_hook hook = nullptr;
		print_hook print = nullptr;
		uint64_t data_base = 0;
		uint16_t mode = 0;
		uint8_t unit_bits = 8;
		uint8_t index_shift = 0;
		uint8_t address_bits = 16;
		uint8_t align = 1;
		bool big = false;
		bool high_first = false;
		normalize_hook normalize = nullptr;
		track_hook track = nullptr;
		open_hook opens = nullptr;
		variant_hook variant = nullptr;
		state_hook advance = nullptr;
		uint32_t clobbered = 0;
		bool delayed = false;
		bool assembles = true;
		bool algebraic = false;
		uint32_t fill = 0;
		assemble_hook special = nullptr;

	};

	int32_t unit_bytes ( const description& cpu );

	uint32_t read_unit ( const description& cpu, const uint8_t* bytes );

	const char* table_name ( const description& cpu, int32_t table, int64_t index );

}