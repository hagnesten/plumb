#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace loader {

	class binary;

}

namespace loader::clr {

	enum class table : uint8_t {

		MODULE = 0x00,
		TYPE_REF = 0x01,
		TYPE_DEF = 0x02,
		FIELD_PTR = 0x03,
		FIELD = 0x04,
		METHOD_PTR = 0x05,
		METHOD_DEF = 0x06,
		PARAM_PTR = 0x07,
		PARAM = 0x08,
		INTERFACE_IMPL = 0x09,
		MEMBER_REF = 0x0A,
		CONSTANT = 0x0B,
		CUSTOM_ATTRIBUTE = 0x0C,
		FIELD_MARSHAL = 0x0D,
		DECL_SECURITY = 0x0E,
		CLASS_LAYOUT = 0x0F,
		FIELD_LAYOUT = 0x10,
		STANDALONE_SIG = 0x11,
		EVENT_MAP = 0x12,
		EVENT_PTR = 0x13,
		EVENT = 0x14,
		PROPERTY_MAP = 0x15,
		PROPERTY_PTR = 0x16,
		PROPERTY = 0x17,
		METHOD_SEMANTICS = 0x18,
		METHOD_IMPL = 0x19,
		MODULE_REF = 0x1A,
		TYPE_SPEC = 0x1B,
		IMPL_MAP = 0x1C,
		FIELD_RVA = 0x1D,
		ENC_LOG = 0x1E,
		ENC_MAP = 0x1F,
		ASSEMBLY = 0x20,
		ASSEMBLY_PROCESSOR = 0x21,
		ASSEMBLY_OS = 0x22,
		ASSEMBLY_REF = 0x23,
		ASSEMBLY_REF_PROCESSOR = 0x24,
		ASSEMBLY_REF_OS = 0x25,
		FILE_ENTRY = 0x26,
		EXPORTED_TYPE = 0x27,
		MANIFEST_RESOURCE = 0x28,
		NESTED_CLASS = 0x29,
		GENERIC_PARAM = 0x2A,
		METHOD_SPEC = 0x2B,
		GENERIC_PARAM_CONSTRAINT = 0x2C,
		USER_STRING = 0x70,

	};

	enum class coded : uint8_t {

		TYPE_DEF_OR_REF,
		HAS_CONSTANT,
		HAS_CUSTOM_ATTRIBUTE,
		HAS_FIELD_MARSHAL,
		HAS_DECL_SECURITY,
		MEMBER_REF_PARENT,
		HAS_SEMANTICS,
		METHOD_DEF_OR_REF,
		MEMBER_FORWARDED,
		IMPLEMENTATION,
		CUSTOM_ATTRIBUTE_TYPE,
		RESOLUTION_SCOPE,
		TYPE_OR_METHOD_DEF,

	};

	enum clause_kind : uint32_t {

		CLAUSE_CATCH = 0,
		CLAUSE_FILTER = 1,
		CLAUSE_FINALLY = 2,
		CLAUSE_FAULT = 4,

	};

	constexpr int32_t table_count = 0x2D;

	enum column_kind : uint8_t {

		HALF = 1,
		FULL = 2,
		NAME = 3,
		GUIDS = 4,
		BLOBS = 5,
		INDEX = 0x40,
		CODED = 0x80,

	};

	struct coded_family {

		uint8_t bits;
		uint8_t count;
		uint8_t tables [ 24 ];

	};

	extern const coded_family families [ 13 ];

	extern const uint8_t schema [ table_count ] [ 10 ];

	struct heap {

		uint64_t offset = 0;
		uint32_t size = 0;

	};

	struct table_info {

		uint32_t rows = 0;
		uint32_t row_size = 0;
		uint64_t offset = 0;
		uint8_t count = 0;
		uint8_t widths [ 10 ] = { };
		uint8_t starts [ 10 ] = { };

	};

	struct type_info {

		uint32_t flags = 0;
		uint32_t name = 0;
		uint32_t space = 0;
		uint32_t extends = 0;
		uint32_t first_field = 0;
		uint32_t field_end = 0;
		uint32_t first_method = 0;
		uint32_t method_end = 0;
		int32_t enclosing = -1;
		int32_t first_property = 0;
		int32_t property_count = 0;
		int32_t first_event = 0;
		int32_t event_count = 0;

	};

	struct field_info {

		uint32_t row = 0;
		int32_t owner = -1;
		uint32_t flags = 0;
		uint32_t name = 0;
		uint32_t signature = 0;

	};

	struct property_info {

		uint32_t row = 0;
		int32_t owner = -1;
		uint32_t flags = 0;
		uint32_t name = 0;
		uint32_t signature = 0;
		int32_t getter = -1;
		int32_t setter = -1;

	};

	struct event_info {

		uint32_t row = 0;
		int32_t owner = -1;
		uint32_t flags = 0;
		uint32_t name = 0;
		uint32_t type = 0;
		int32_t adder = -1;
		int32_t remover = -1;

	};

	struct method_info {

		uint32_t row = 0;
		int32_t owner = -1;
		uint32_t rva = 0;
		uint32_t flags = 0;
		uint32_t impl_flags = 0;
		uint32_t name = 0;
		uint32_t signature = 0;
		uint64_t header = 0;
		uint64_t code = 0;
		uint32_t code_size = 0;
		uint32_t locals = 0;
		uint16_t max_stack = 0;
		uint8_t header_size = 0;
		bool fat = false;
		bool body = false;
		int32_t first_clause = 0;
		int32_t clause_count = 0;

	};

	struct clause {

		uint32_t flags = 0;
		uint32_t try_offset = 0;
		uint32_t try_length = 0;
		uint32_t handler_offset = 0;
		uint32_t handler_length = 0;
		uint32_t extra = 0;

	};

	struct field_data {

		uint32_t field = 0;
		uint32_t rva = 0;

	};

	struct reference_cache;

	struct debug_names;

	class model {

	public:

		bool parse ( const binary& file, uint32_t header_rva, uint32_t header_size );

		uint32_t cell ( table which, uint32_t row, int32_t column ) const;

		uint32_t rows ( table which ) const;

		const char* string ( uint32_t index ) const;

		bool blob ( uint32_t index, const uint8_t*& at, uint32_t& length ) const;

		bool user_string ( uint32_t index, const uint8_t*& chars, uint32_t& count ) const;

		uint64_t user_string_address ( uint32_t index ) const;

		int32_t method_at ( uint64_t address ) const;

		int32_t method_row ( uint32_t row ) const;

		int32_t method_token ( uint32_t token ) const;

		uint64_t field_address ( uint32_t row ) const;

		uint32_t decode_coded ( coded kind, uint32_t value ) const;

		const binary* file = nullptr;
		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t image_base = 0;
		uint32_t flags = 0;
		uint32_t entry_token = 0;
		uint16_t major = 0;
		uint16_t minor = 0;
		uint8_t heap_sizes = 0;
		bool tables_ok = false;
		base::text version;
		heap strings;
		heap user_strings;
		heap blobs;
		heap guids;
		table_info tables [ table_count ];
		base::list < type_info > types;
		base::list < method_info > methods;
		base::list < field_info > fields;
		base::list < property_info > properties;
		base::list < event_info > events;
		base::list < clause > clauses;
		base::list < int32_t > by_code;
		base::list < field_data > field_rvas;
		int32_t bodies = 0;
		int32_t bad_bodies = 0;
		mutable reference_cache* references = nullptr;
		mutable debug_names* debug = nullptr;
		mutable bool debug_tried = false;

	private:

		bool read_tables ( uint64_t at, uint32_t length, bool uncompressed );

		void read_types ( );

		void read_members ( );

		void read_bodies ( );

		bool read_body ( method_info& item );

		uint32_t list_target ( table pointer, uint32_t index ) const;

		uint32_t u16 ( uint64_t offset ) const;

		uint32_t u32 ( uint64_t offset ) const;

	};

	uint32_t compressed ( const uint8_t*& at, const uint8_t* end, bool& ok );

	int32_t compressed_signed ( const uint8_t*& at, const uint8_t* end, bool& ok );

}
