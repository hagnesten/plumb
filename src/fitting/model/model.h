#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace fitting {

	enum class kind : int32_t {

		HEX8,
		HEX16,
		HEX32,
		HEX64,
		INT8,
		INT16,
		INT32,
		INT64,
		UINT8,
		UINT16,
		UINT32,
		UINT64,
		BOOL,
		FLOAT,
		DOUBLE,
		VEC2,
		VEC3,
		VEC4,
		MAT3,
		MAT4,
		TEXT,
		WTEXT,
		TEXT_POINTER,
		WTEXT_POINTER,
		POINTER,
		INSTANCE,
		ARRAY,
		VTABLE,
		FUNCTION,
		COUNT,

	};

	struct node {

		kind type = kind::HEX64;
		kind element = kind::INT32;
		base::text name;
		base::text comment;
		int32_t length = 0;
		int32_t target = -1;
		bool open = false;

	};

	struct klass {

		base::text name;
		base::text address;
		base::list < node > nodes;

	};

	struct model {

		base::list < klass > classes;

	};

	constexpr int32_t kind_count = static_cast < int32_t > ( kind::COUNT );

	extern const wchar_t* const kind_names [ kind_count ];

	extern const wchar_t* const kind_keys [ kind_count ];

	bool is_hex ( kind type );

	bool is_pointer ( kind type );

	bool needs_class ( kind type );

	int32_t fixed_size ( kind type, int32_t pointer_size );

	int32_t node_size ( const model& m, const node& item, int32_t pointer_size, int32_t depth = 0 );

	int32_t class_size ( const model& m, int32_t index, int32_t pointer_size, int32_t depth = 0 );

	int32_t node_offset ( const model& m, int32_t index, int32_t at, int32_t pointer_size );

	int32_t node_at_offset ( const model& m, int32_t index, int32_t offset, int32_t pointer_size );

	kind kind_from_key ( const wchar_t* key );

	kind hex_of_size ( int32_t size );

	void fill_hex ( base::list < node >& nodes, int32_t at, int32_t bytes );

	int32_t add_class ( model& m, const wchar_t* name, const wchar_t* address, int32_t bytes );

	bool remove_class ( model& m, int32_t index );

	void add_bytes ( model& m, int32_t index, int32_t at, int32_t bytes );

	void remove_nodes ( model& m, int32_t index, int32_t first, int32_t count );

	bool retype ( model& m, int32_t index, int32_t at, kind type, int32_t pointer_size );

	bool move_node ( model& m, int32_t index, int32_t from, int32_t to );

	int32_t find_class ( const model& m, const wchar_t* name );

	void unique_name ( const model& m, const wchar_t* stem, base::writer& out );

	void field_name ( const node& item, int32_t offset, base::writer& out );

	void class_line ( const model& m, int32_t index, base::writer& out );

	void node_line ( const node& item, base::writer& out );

	bool parse_class ( model& m, uint64_t index, const wchar_t* rest );

	bool parse_node ( model& m, uint64_t index, const wchar_t* rest );

}
