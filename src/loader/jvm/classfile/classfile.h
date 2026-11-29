#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace loader::jvm {

	enum pool_tag : uint8_t {

		POOL_UTF8 = 1,
		POOL_INTEGER = 3,
		POOL_FLOAT = 4,
		POOL_LONG = 5,
		POOL_DOUBLE = 6,
		POOL_CLASS = 7,
		POOL_STRING = 8,
		POOL_FIELD = 9,
		POOL_METHOD = 10,
		POOL_INTERFACE_METHOD = 11,
		POOL_NAME_TYPE = 12,
		POOL_HANDLE = 15,
		POOL_METHOD_TYPE = 16,
		POOL_DYNAMIC = 17,
		POOL_INVOKE_DYNAMIC = 18,
		POOL_MODULE = 19,
		POOL_PACKAGE = 20,

	};

	struct pool_entry {

		uint8_t tag = 0;
		uint64_t offset = 0;
		uint16_t a = 0;
		uint16_t b = 0;

	};

	struct class_info {

		uint64_t offset = 0;
		uint32_t size = 0;
		uint16_t minor = 0;
		uint16_t major = 0;
		uint16_t access = 0;
		uint16_t this_class = 0;
		uint16_t super_class = 0;
		uint16_t source_file = 0;
		uint16_t interface_count = 0;
		uint64_t interfaces = 0;
		int32_t first_pool = 0;
		uint32_t pool_count = 0;
		int32_t first_method = 0;
		int32_t method_count = 0;
		int32_t first_field = 0;
		int32_t field_count = 0;

	};

	struct method_info {

		int32_t owner = -1;
		uint16_t access = 0;
		uint16_t name = 0;
		uint16_t descriptor = 0;
		uint64_t code = 0;
		uint32_t code_size = 0;
		uint16_t max_stack = 0;
		uint16_t max_locals = 0;
		uint64_t handlers = 0;
		uint16_t handler_count = 0;
		bool body = false;

	};

	struct field_info {

		int32_t owner = -1;
		uint16_t access = 0;
		uint16_t name = 0;
		uint16_t descriptor = 0;

	};

	struct handler {

		uint16_t start = 0;
		uint16_t end = 0;
		uint16_t target = 0;
		uint16_t type = 0;

	};

	struct method_key {

		uint64_t hash = 0;
		int32_t method = -1;

	};

	class model {

	public:

		bool add_class ( uint64_t offset, uint32_t length );

		void finish ( );

		const pool_entry* entry ( int32_t owner, uint32_t index ) const;

		bool utf8 ( int32_t owner, uint32_t index, const uint8_t*& at, uint32_t& length ) const;

		bool class_name ( int32_t owner, uint32_t index, const uint8_t*& at, uint32_t& length ) const;

		bool same ( int32_t owner, uint32_t index, const char* text ) const;

		int32_t method_at ( uint64_t offset ) const;

		int32_t resolve ( int32_t owner, uint32_t index ) const;

		handler handler_at ( int32_t method, uint32_t index ) const;

		uint16_t u16 ( uint64_t offset ) const;

		uint32_t u32 ( uint64_t offset ) const;

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t base = 0;
		base::list < class_info > classes;
		base::list < pool_entry > pool;
		base::list < method_info > methods;
		base::list < field_info > fields;
		base::list < int32_t > by_code;
		base::list < method_key > keys;
		int32_t bodies = 0;
		int32_t skipped = 0;

	private:

		bool skip_attributes ( int32_t owner, uint64_t& at, uint64_t end, method_info* method, class_info* type );

		uint64_t key ( const uint8_t* owner, uint32_t owner_length, const uint8_t* name, uint32_t name_length, const uint8_t* shape, uint32_t shape_length ) const;

	};

}
