#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace loader::idb {

	enum class section_kind : int32_t {

		ID0,
		ID1,
		NAMES,
		SEGMENTS,
		TYPES,
		ID2,
		COUNT,

	};

	struct section_entry {

		uint64_t offset = 0;
		uint64_t stored = 0;
		uint64_t size = 0;
		uint32_t checksum = 0;
		uint32_t computed = 0;
		uint32_t head = 9;
		uint8_t method = 0;
		bool present = false;
		bool checked = false;
		bool matches = false;

	};

	enum class header_layout : int32_t {

		UNSIGNED,
		EARLY,
		CURRENT,

	};

	struct file_header {

		char magic [ 5 ] = { };
		uint16_t version = 0;
		bool wide = false;
		header_layout layout = header_layout::CURRENT;
		section_entry sections [ 6 ];

	};

	struct record {

		uint32_t key = 0;
		uint32_t value = 0;
		uint16_t key_size = 0;
		uint16_t value_size = 0;

	};

	struct tree {

		base::list < uint8_t > bytes;
		base::list < record > records;
		uint32_t page_size = 0;
		uint32_t root = 0;
		uint32_t pages = 0;
		uint32_t declared = 0;
		uint32_t visited = 0;
		uint32_t format = 20;
		bool sorted = true;

	};

	struct flag_range {

		uint64_t start = 0;
		uint64_t end = 0;
		uint64_t offset = 0;

	};

	struct flag_map {

		base::list < uint8_t > bytes;
		base::list < flag_range > ranges;

	};

	struct name_entry {

		uint64_t address = 0;
		base::text text;
		bool automatic = false;

	};

	struct comment_entry {

		uint64_t address = 0;
		base::text text;
		bool repeatable = false;
		bool automatic = false;

	};

	struct extra_line {

		uint64_t address = 0;
		uint32_t line = 0;
		bool posterior = false;
		base::text text;

	};

	struct tail_entry {

		uint64_t start = 0;
		uint64_t end = 0;
		uint64_t owner = 0;

	};

	struct typed_entry {

		uint64_t address = 0;
		int32_t type = -1;
		int32_t fields = -1;

	};

	struct function_entry {

		uint64_t start = 0;
		uint64_t end = 0;
		uint32_t flags = 0;

	};

	struct segment_entry {

		uint64_t start = 0;
		uint64_t end = 0;
		base::text name;
		base::text kind;
		uint32_t permissions = 0;
		uint32_t bitness = 0;
		uint32_t type = 0;

	};

	struct prototype_entry {

		uint64_t address = 0;
		base::text text;
		bool user = false;

	};

	struct member_entry {

		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t flags = 0;
		base::text name;
		base::text type;
		base::text comment;

	};

	struct struct_entry {

		uint64_t node = 0;
		uint64_t size = 0;
		uint32_t properties = 0;
		bool is_union = false;
		base::text name;
		base::text comment;
		base::list < member_entry > members;

	};

	struct enum_member {

		uint64_t value = 0;
		uint64_t mask = 0;
		base::text name;

	};

	struct enum_entry {

		uint64_t node = 0;
		uint32_t width = 0;
		bool bitfield = false;
		bool from_library = false;
		base::text name;
		base::text comment;
		base::list < enum_member > members;

	};

	struct local_type {

		uint32_t ordinal = 0;
		base::text name;
		base::text declaration;
		base::list < uint8_t > type;
		base::list < uint8_t > fields;

	};

	struct database {

		file_header header;
		tree index;
		flag_map flags;
		bool wide = false;
		bool has_flags = false;
		uint64_t node_base = 0;
		uint64_t root = 0;
		base::text input_path;
		base::text version;
		base::text processor;
		uint8_t md5 [ 16 ] = { };
		uint8_t sha256 [ 32 ] = { };
		bool has_md5 = false;
		bool has_sha256 = false;
		uint64_t input_size = 0;
		uint32_t input_crc = 0;
		uint64_t image_base = 0;
		int32_t extra_lines = 0;
		int32_t data_types = 0;
		base::list < name_entry > names;
		base::list < comment_entry > comments;
		base::list < comment_entry > function_comments;
		base::list < extra_line > extra;
		base::list < typed_entry > typed;
		base::list < function_entry > functions;
		base::list < tail_entry > tails;
		base::list < segment_entry > segments;
		base::list < prototype_entry > prototypes;
		base::list < struct_entry > structs;
		base::list < enum_entry > enums;
		base::list < local_type > local_types;
		base::list < base::text > notes;

	};

}
