#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "loader/dwarf/model/model.h"

namespace loader::dwarf {

	int32_t self_test ( wchar_t* report, int32_t room );

	struct test_report {

		wchar_t* out = nullptr;
		int32_t room = 0;
		int32_t length = 0;
		int32_t failures = 0;
		int32_t passed = 0;

		void put ( const wchar_t* text );

		void number ( int64_t value );

		void check ( bool good, const wchar_t* what );

		void same ( const wchar_t* got, const wchar_t* want, const wchar_t* what );

	};

	struct byte_builder {

		base::list < uint8_t > bytes;
		bool big = false;
		bool wide = false;

		void sized ( uint64_t value, uint32_t width );

		void u8 ( uint64_t value );

		void u16 ( uint64_t value );

		void u32 ( uint64_t value );

		void u64 ( uint64_t value );

		void offset ( uint64_t value );

		void uleb ( uint64_t value );

		void sleb ( int64_t value );

		void text ( const char* value );

		size_t open_length ( );

		void close_length ( size_t start );

		size_t hold ( uint32_t width );

		void patch ( size_t at, uint64_t value, uint32_t width );

		size_t size ( ) const;

	};

	struct test_strings {

		byte_builder pool;
		base::list < uint64_t > offsets;

		int32_t add ( const char* value );

	};

	void test_inflate ( test_report& report );

	void test_dwarf4 ( test_report& report );

	void test_dwarf5 ( test_report& report, bool big, bool wide );

	void test_cycles ( test_report& report );

	void test_damage ( test_report& report );

	const variable* find_variable ( const base::list < variable >& items, const wchar_t* name );

	const type_record* find_record ( const result& data, const wchar_t* name );

}
