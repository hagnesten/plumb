#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/pool/pool.h"
#include "typelib/targets/targets.h"

namespace typelib {

	enum class type_kind : uint8_t {

		BUILTIN,
		POINTER,
		ARRAY,
		STRUCTURE,
		UNIFIED,
		ENUMERATED,
		FUNCTION,
		TYPEDEF,
		QUALIFIED,
		COUNT,

	};

	enum class basic : uint8_t {

		NOTHING,
		BOOLEAN,
		PLAIN_CHAR,
		SIGNED_CHAR,
		UNSIGNED_CHAR,
		SHORT_INT,
		UNSIGNED_SHORT,
		PLAIN_INT,
		UNSIGNED_INT,
		LONG_INT,
		UNSIGNED_LONG,
		LONG_LONG,
		UNSIGNED_LONG_LONG,
		INT128,
		UNSIGNED_INT128,
		HALF_FLOAT,
		SINGLE_FLOAT,
		DOUBLE_FLOAT,
		LONG_DOUBLE,
		QUAD_FLOAT,
		COMPLEX_FLOAT,
		COMPLEX_DOUBLE,
		COMPLEX_LONG_DOUBLE,
		VA_LIST,
		COUNT,

	};

	enum class convention : uint8_t {

		DEFAULT,
		CDECL_CONV,
		STDCALL_CONV,
		FASTCALL_CONV,
		THISCALL_CONV,
		VECTORCALL_CONV,
		PASCAL_CONV,
		REGCALL_CONV,
		MS_ABI_CONV,
		SYSV_ABI_CONV,
		COUNT,

	};

	enum qualifier_bit : uint8_t {

		QUAL_CONST = 1,
		QUAL_VOLATILE = 2,
		QUAL_RESTRICT = 4,
		QUAL_ATOMIC = 8,
		QUAL_PTR32 = 16,

	};

	enum type_flag : uint16_t {

		TYPE_COMPLETE = 1,
		TYPE_PACKED = 2,
		TYPE_VARIADIC = 4,
		TYPE_UNSPECIFIED = 8,
		TYPE_FLEXIBLE = 16,
		TYPE_FIXED_ENUM = 32,

	};

	enum field_flag : uint8_t {

		FIELD_BITFIELD = 1,
		FIELD_PACKED = 2,

	};

	enum function_flag : uint8_t {

		FUNCTION_INLINE = 1,
		FUNCTION_BODY = 2,
		FUNCTION_STATIC = 4,

	};

	struct type_entry {

		type_kind kind = type_kind::BUILTIN;
		basic primitive = basic::NOTHING;
		uint8_t quals = 0;
		convention call = convention::DEFAULT;
		uint16_t flags = 0;
		int16_t pack = 0;
		uint32_t name = 0;
		int32_t target = -1;
		int32_t first = 0;
		int32_t count = 0;
		int64_t length = 0;
		int64_t size = 0;
		int32_t align = 1;
		int32_t required = 0;
		int32_t file = -1;
		int32_t line = 0;

	};

	struct field_entry {

		uint32_t name = 0;
		int32_t type = -1;
		int64_t offset = 0;
		int32_t bit = 0;
		int32_t width = 0;
		int32_t align = 0;
		uint8_t flags = 0;

	};

	struct param_entry {

		uint32_t name = 0;
		int32_t type = -1;

	};

	struct constant_entry {

		uint32_t name = 0;
		int64_t value = 0;
		int32_t owner = -1;

	};

	struct function_entry {

		uint32_t name = 0;
		int32_t type = -1;
		int32_t file = -1;
		int32_t line = 0;
		uint8_t flags = 0;

	};

	struct store_counts {

		int32_t structs = 0;
		int32_t unions = 0;
		int32_t enums = 0;
		int32_t typedefs = 0;
		int32_t functions = 0;
		int32_t constants = 0;
		int32_t fields = 0;
		int32_t types = 0;

	};

	extern const char* const basic_names [ static_cast < int32_t > ( basic::COUNT ) ];

	extern const char* const convention_names [ static_cast < int32_t > ( convention::COUNT ) ];

	int32_t basic_size ( const target_info& info, basic kind, int32_t& align );

	bool basic_unsigned ( const target_info& info, basic kind );

	bool basic_integer ( basic kind );

	bool basic_floating ( basic kind );

	class store {

	public:

		store ( );

		store ( const store& ) = delete;

		store& operator= ( const store& ) = delete;

		void set_target ( target_kind kind );

		void clear ( );

		int32_t builtin ( basic kind );

		int32_t pointer_to ( int32_t target );

		int32_t array_of ( int32_t element, int64_t length );

		int32_t qualified ( int32_t target, uint8_t quals );

		int32_t function_type ( int32_t result, const base::list < param_entry >& list, uint16_t flags, convention call );

		int32_t new_record ( type_kind kind, uint32_t name );

		int32_t new_enum ( uint32_t name );

		int32_t new_typedef ( uint32_t name, int32_t target );

		int32_t tag ( uint32_t name ) const;

		int32_t typedef_named ( uint32_t name ) const;

		int32_t function_named ( uint32_t name ) const;

		int32_t constant_named ( uint32_t name ) const;

		void set_tag ( uint32_t name, int32_t type );

		void set_typedef ( uint32_t name, int32_t type );

		void set_function ( uint32_t name, int32_t index );

		void set_constant ( uint32_t name, int32_t index );

		int32_t find_tag ( const char* text ) const;

		int32_t find_typedef ( const char* text ) const;

		int32_t find_function ( const char* text ) const;

		int32_t find_constant ( const char* text ) const;

		int32_t find_type ( const char* text ) const;

		int32_t strip ( int32_t type ) const;

		uint8_t qualifiers_of ( int32_t type ) const;

		int64_t size_of ( int32_t type ) const;

		int32_t align_of ( int32_t type ) const;

		int32_t required_of ( int32_t type ) const;

		bool complete ( int32_t type ) const;

		bool is_record ( int32_t type ) const;

		bool is_integer ( int32_t type ) const;

		bool is_unsigned ( int32_t type ) const;

		bool is_pointer ( int32_t type ) const;

		int32_t member ( int32_t record, uint32_t name, int64_t& offset, int32_t depth = 0 ) const;

		bool member_path ( int32_t type, const char* path, int64_t& offset, int32_t& field ) const;

		const char* name_of ( uint32_t name ) const;

		store_counts counts ( ) const;

		void rebuild_names ( );

		target_info info;
		pool names;
		base::list < type_entry > types;
		base::list < field_entry > fields;
		base::list < param_entry > params;
		base::list < constant_entry > constants;
		base::list < function_entry > functions;

	private:

		base::list < int32_t > tag_of;
		base::list < int32_t > typedef_of;
		base::list < int32_t > function_of;
		base::list < int32_t > constant_of;
		base::list < int32_t > slots;
		int32_t used_slots = 0;
		int32_t basic_ids [ static_cast < int32_t > ( basic::COUNT ) ] = { };

		uint32_t derived_hash ( type_kind kind, int32_t target, int64_t length, uint8_t quals ) const;

		int32_t find_derived ( type_kind kind, int32_t target, int64_t length, uint8_t quals ) const;

		void add_derived ( int32_t type );

		void grow_slots ( );

		void seed ( );

		static void put ( base::list < int32_t >& map, uint32_t name, int32_t value );

		static int32_t get ( const base::list < int32_t >& map, uint32_t name );

	};

}
