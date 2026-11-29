#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace loader::dwarf {

	enum class place : int32_t {

		NONE,
		REGISTER,
		REGISTER_OFFSET,
		FRAME_OFFSET,
		CFA,
		ADDRESS,
		TLS,
		CONSTANT,
		LIST,
		UNKNOWN,

	};

	struct location {

		place type = place::NONE;
		int32_t reg = -1;
		int64_t offset = 0;
		uint64_t address = 0;
		bool indirect = false;
		bool partial = false;

	};

	struct address_range {

		uint64_t start = 0;
		uint64_t end = 0;

	};

	struct ranged_location {

		uint64_t start = 0;
		uint64_t end = 0;
		location where;

	};

	struct variable {

		base::text name;
		base::text type;
		location where;
		base::list < ranged_location > ranges;
		int32_t file = -1;
		uint32_t line = 0;
		bool artificial = false;

	};

	struct inline_call {

		base::text name;
		base::text linkage;
		uint64_t start = 0;
		uint64_t end = 0;
		base::list < address_range > extra;
		int32_t call_file = -1;
		uint32_t call_line = 0;
		int32_t depth = 0;

	};

	struct function {

		base::text name;
		base::text qualified;
		base::text linkage;
		base::text returns;
		uint64_t start = 0;
		uint64_t end = 0;
		base::list < address_range > extra;
		int32_t file = -1;
		uint32_t line = 0;
		int32_t unit = -1;
		bool inlined = false;
		bool external = false;
		bool artificial = false;
		bool variadic = false;
		location frame_base;
		base::list < variable > parameters;
		base::list < variable > locals;
		base::list < inline_call > inlines;

	};

	enum class record_kind : int32_t {

		STRUCT,
		CLASS,
		UNION,
		ENUM,
		TYPEDEF,

	};

	struct member {

		base::text name;
		base::text type;
		uint64_t offset = 0;
		uint64_t bit_offset = 0;
		uint32_t bit_size = 0;
		bool base_class = false;
		bool artificial = false;

	};

	struct enumerator {

		base::text name;
		int64_t value = 0;

	};

	struct type_record {

		record_kind type = record_kind::STRUCT;
		base::text name;
		uint64_t size = 0;
		int32_t file = -1;
		uint32_t line = 0;
		base::text target;
		int32_t refers = -1;
		base::list < member > members;
		base::list < enumerator > values;

	};

	struct global {

		base::text name;
		base::text qualified;
		base::text linkage;
		base::text type;
		uint64_t address = 0;
		int32_t file = -1;
		uint32_t line = 0;
		bool tls = false;
		bool external = false;
		bool local_static = false;

	};

	struct line_row {

		uint64_t address = 0;
		int32_t file = -1;
		uint32_t line = 0;
		uint16_t column = 0;
		bool is_stmt = false;
		bool end_sequence = false;

	};

	struct unit_info {

		base::text name;
		base::text comp_dir;
		base::text producer;
		uint64_t offset = 0;
		uint32_t language = 0;
		uint16_t version = 0;
		uint8_t unit_type = 0;
		uint8_t address_size = 0;
		bool wide = false;
		bool broken = false;

	};

	struct function_span {

		uint64_t start = 0;
		uint64_t end = 0;
		int32_t function = -1;

	};

	struct options {

		bool functions = true;
		bool locals = true;
		bool types = true;
		bool globals = true;
		bool lines = true;
		bool dead_zero = false;
		int32_t problem_limit = 64;

	};

	struct result {

		bool found = false;
		base::list < function > functions;
		base::list < type_record > types;
		base::list < global > globals;
		base::list < line_row > lines;
		base::list < base::text > files;
		base::list < unit_info > units;
		base::list < function_span > spans;
		base::list < base::text > problems;
		int64_t entries = 0;

		void clear ( );

	};

	const line_row* find_line ( const result& data, uint64_t address );

	const function* find_function ( const result& data, uint64_t address );

	const wchar_t* file_name ( const result& data, int32_t file );

}
