#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "loader/dwarf/model/model.h"
#include "loader/dwarf/hash/hash.h"
#include "loader/dwarf/reader/reader.h"

namespace loader::dwarf {

	enum class part : int32_t {

		INFO,
		ABBREV,
		STR,
		LINE_STR,
		STR_OFFSETS,
		ADDR,
		RANGES,
		RNGLISTS,
		LOC,
		LOCLISTS,
		LINE,
		TYPES,

	};

	constexpr int32_t part_count = 12;

	constexpr uint64_t types_bit = 1ull << 63;

	constexpr int32_t nesting_limit = 1024;

	constexpr int32_t chain_limit = 8;

	constexpr int32_t render_limit = 48;

	constexpr int32_t scope_limit = 64;

	constexpr int32_t entry_limit = 0x7FFFFF00;

	struct section_data {

		const uint8_t* data = nullptr;
		uint64_t size = 0;

	};

	enum class value_kind : uint8_t {

		NONE,
		ADDRESS,
		ADDRX,
		CONSTANT,
		SIGNED,
		STRING,
		STRP,
		LINE_STRP,
		STRX,
		REFERENCE,
		SIGNATURE,
		BLOCK,
		FLAG,
		OFFSET,
		RNGLISTX,
		LOCLISTX,
		FOREIGN,

	};

	struct form_value {

		value_kind kind = value_kind::NONE;
		uint8_t width = 0;
		uint16_t form = 0;
		uint64_t number = 0;
		const uint8_t* block = nullptr;
		uint64_t length = 0;

		bool present ( ) const {

			return kind != value_kind::NONE;

		}

	};

	struct abbrev_spec {

		uint16_t name = 0;
		uint16_t form = 0;
		int64_t implicit = 0;

	};

	struct abbrev {

		uint64_t code = 0;
		uint32_t tag = 0;
		uint32_t first = 0;
		uint32_t count = 0;
		uint32_t fixed = 0;
		uint16_t addresses = 0;
		uint16_t offsets = 0;
		uint16_t ref_addrs = 0;
		bool children = false;
		bool variable = false;
		bool valid = true;

	};

	struct abbrev_table {

		uint64_t offset = 0;
		uint32_t first = 0;
		uint32_t count = 0;
		bool dense = false;

	};

	struct unit_shape {

		uint64_t offset = 0;
		uint16_t version = 0;
		uint8_t address_size = 0;
		uint8_t offset_size = 4;

	};

	struct unit {

		unit_shape shape;
		part where = part::INFO;
		uint8_t unit_type = 0;
		uint64_t end = 0;
		uint64_t die_start = 0;
		int32_t table = -1;
		uint64_t signature = 0;
		uint64_t type_offset = 0;
		int32_t first_die = 0;
		int32_t die_count = 0;
		uint64_t base_address = 0;
		uint64_t addr_base = 0;
		uint64_t str_offsets_base = 0;
		uint64_t rnglists_base = 0;
		uint64_t loclists_base = 0;
		uint64_t ranges_base = 0;
		bool has_rnglists_base = false;
		bool has_loclists_base = false;
		uint32_t language = 0;
		bool c_family = false;
		bool has_lines = false;
		uint64_t stmt_list = 0;
		const uint8_t* comp_dir = nullptr;
		uint64_t comp_dir_length = 0;
		int32_t files_first = 0;
		int32_t files_count = 0;
		int32_t info = -1;
		bool broken = false;

	};

	struct die_view {

		int32_t index = -1;
		int32_t unit = -1;
		uint32_t tag = 0;
		bool children = false;
		form_value name;
		form_value linkage;
		form_value type;
		form_value specification;
		form_value origin;
		form_value containing;
		form_value signature;
		form_value low_pc;
		form_value high_pc;
		form_value entry_pc;
		form_value ranges;
		form_value location;
		form_value frame_base;
		form_value const_value;
		form_value byte_size;
		form_value bit_size;
		form_value bit_offset;
		form_value data_bit_offset;
		form_value member_location;
		form_value upper_bound;
		form_value lower_bound;
		form_value count;
		form_value decl_file;
		form_value decl_line;
		form_value call_file;
		form_value call_line;
		form_value encoding;
		form_value inline_kind;
		form_value stmt_list;
		form_value comp_dir;
		form_value producer;
		form_value language;
		form_value str_offsets_base;
		form_value addr_base;
		form_value rnglists_base;
		form_value loclists_base;
		form_value gnu_ranges_base;
		bool external = false;
		bool declaration = false;
		bool artificial = false;

	};

	struct line_table_ref {

		uint64_t offset = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct pending_typedef {

		int32_t record = -1;
		int32_t target = -1;

	};

	struct context {

		section_data parts [ part_count ];
		bool big = false;
		uint8_t address_size = 8;
		options settings;
		result* out = nullptr;
		base::list < base::list < uint8_t > > owned;
		base::list < abbrev_spec > specs;
		base::list < abbrev > abbrevs;
		base::list < abbrev_table > tables;
		hash_table table_index;
		base::list < unit > units;
		base::list < uint64_t > die_keys;
		base::list < int32_t > die_parents;
		base::list < uint32_t > die_abbrevs;
		hash_table signatures;
		base::list < int32_t > unit_files;
		base::list < line_table_ref > line_tables;
		hash_table line_index;
		hash_table file_index;
		hash_table cache;
		hash_table names;
		base::list < base::text > rendered;
		hash_table record_of_die;
		hash_table record_keys;
		hash_table record_names;
		base::list < pending_typedef > typedefs;
		base::list < wchar_t > scratch;

		const section_data& section ( part which ) const {

			return parts [ static_cast < int32_t > ( which ) ];

		}

	};

	int32_t unit_of ( const context& state, int32_t die );

	int32_t die_at ( const context& state, uint64_t key );

	uint32_t tag_of ( const context& state, int32_t die );

	int32_t parent_of ( const context& state, int32_t die );

	int32_t child_after ( const context& state, int32_t parent, int32_t after );

	void problem ( context& state, const wchar_t* text, uint64_t offset );

	void append_text ( base::list < wchar_t >& out, const wchar_t* text );

	void append_utf8 ( base::list < wchar_t >& out, const uint8_t* text, uint64_t length );

	void append_number ( base::list < wchar_t >& out, uint64_t value );

	void finish_text ( base::list < wchar_t >& buffer, base::text& out );

	void make_text ( context& state, const uint8_t* text, uint64_t length, base::text& out );

	bool tombstone ( const context& state, const unit& owner, uint64_t address );

}
