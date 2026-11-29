#pragma once

#include "loader/binary/binary.h"

namespace loader {

	extern const uint8_t le_test_compressed [ ];

	extern const int32_t le_test_compressed_size;

	extern const uint8_t le_test_expanded [ ];

	extern const int32_t le_test_expanded_size;

	extern const uint8_t le_test_iterated [ ];

	extern const int32_t le_test_iterated_size;

	extern const uint8_t le_test_records [ ];

	extern const int32_t le_test_records_size;

	extern const uint8_t le_test_code16_records [ ];

	extern const int32_t le_test_code16_records_size;

	extern const uint8_t le_test_entries [ ];

	extern const int32_t le_test_entries_size;

	extern const uint8_t le_test_le_records [ ];

	extern const int32_t le_test_le_records_size;

	void le_test_put ( base::list < uint8_t >& out, uint64_t at, uint32_t value, int32_t size );

	void le_test_copy ( base::list < uint8_t >& out, uint64_t at, const uint8_t* bytes, int32_t count );

	uint64_t le_test_name ( base::list < uint8_t >& out, uint64_t at, const char* text, int32_t ordinal );

	void le_test_object ( base::list < uint8_t >& out, uint64_t at, uint32_t size, uint32_t base_address, uint32_t flags, uint32_t first, uint32_t count );

	void le_test_lx_page ( base::list < uint8_t >& out, uint64_t at, uint32_t offset, uint32_t size, uint32_t flags );

	void le_test_header ( base::list < uint8_t >& out, bool lx, uint32_t pages, uint32_t objects, uint32_t page_size, uint32_t shift );

	void le_test_build_lx ( base::list < uint8_t >& out );

	void le_test_build_le ( base::list < uint8_t >& out );

	bool le_test_value ( const binary& file, uint64_t linear, int32_t size, uint32_t expected );

	bool le_test_label ( const binary& file, uint64_t address, const wchar_t* name );

	const exported* le_test_export ( const binary& file, uint32_t ordinal );

	bool le_test_exepack ( );

	bool le_test_iterate ( );

	bool le_test_words ( );

	bool le_test_malformed ( );

	bool le_test_lx_pages ( );

	bool le_test_lx_fixups ( );

	bool le_test_lx_entries ( );

	bool le_test_le_image ( );

	bool le_test_bare ( );

	int32_t le_self_test ( wchar_t* report, int32_t room );

}
