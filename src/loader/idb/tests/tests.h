#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct test_log {

		wchar_t* out = nullptr;
		int32_t room = 0;
		int32_t length = 0;
		int32_t failures = 0;
		int32_t passed = 0;

		void put ( const wchar_t* text );

		void check ( bool good, const wchar_t* what );

		void same ( const wchar_t* got, const wchar_t* want, const wchar_t* what );

	};

	struct test_page {

		base::list < uint8_t > bytes;
		uint32_t count = 0;
		uint32_t top = 0;
		bool narrow = false;

		void open ( uint32_t size, uint32_t first );

		void leaf ( uint32_t indent, const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size );

		void index ( uint32_t child, const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size );

		uint32_t place ( const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size );

	};

	struct test_key {

		uint8_t bytes [ 64 ] = { };
		uint32_t size = 0;

		test_key& text ( const char* value );

		test_key& u8 ( uint32_t value );

		test_key& be32 ( uint32_t value );

	};

	extern const uint8_t sample_function_type [ 8 ];

	extern const uint8_t sample_function_fields [ 12 ];

	extern const uint8_t sample_cdecl_type [ 10 ];

	extern const uint8_t sample_ordinal_type [ 14 ];

	extern const uint8_t sample_pointer_type [ 10 ];

	extern const uint8_t sample_packed [ 12 ];

	void put_le ( base::list < uint8_t >& out, uint64_t value, uint32_t width );

	extern const uint8_t usercall_types [ 9 ] [ 40 ];

	extern const uint32_t usercall_sizes [ 9 ];

	extern const uint8_t usercall_fields [ 9 ] [ 16 ];

	extern const uint32_t usercall_field_sizes [ 9 ];

	extern const bool usercall_wide [ 9 ];

	extern const wchar_t* const usercall_texts [ 9 ];

	void build_tree ( base::list < uint8_t >& out, const base::list < test_key >& keys, const base::list < test_key >& values, uint32_t page_size );

	void build_tree ( base::list < uint8_t >& out, const base::list < test_key >& keys, const base::list < test_key >& values, uint32_t page_size, uint32_t format );

	void build_file ( base::list < uint8_t >& out, const base::list < uint8_t >& tree_bytes, bool compress );

	void build_layout_file ( base::list < uint8_t >& out, const base::list < uint8_t >& tree_bytes, header_layout layout, char magic, uint16_t version, bool checksum );

	void sample_keys ( base::list < test_key >& keys, base::list < test_key >& values );

	void test_usercall ( test_log& log );

	void test_prototypes ( test_log& log );

	void test_layouts ( test_log& log );

	void test_checksums ( test_log& log );

	void test_extras ( test_log& log );

	void test_member_types ( test_log& log );

	void test_packed ( test_log& log );

	void test_tree ( test_log& log );

	void test_netnodes ( test_log& log, bool compress );

	void test_types ( test_log& log );

	void test_damage ( test_log& log );

}
