#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct ne_test_layout {

		uint64_t code = 0;
		uint64_t data = 0;

	};

	void ne_test_byte ( base::list < uint8_t >& out, uint32_t value );

	void ne_test_word ( base::list < uint8_t >& out, uint32_t value );

	void ne_test_set16 ( base::list < uint8_t >& out, uint64_t at, uint32_t value );

	void ne_test_pascal ( base::list < uint8_t >& out, const char* text );

	void ne_test_align ( base::list < uint8_t >& out, uint32_t unit );

	void ne_test_sample ( base::list < uint8_t >& out, ne_test_layout& layout );

	bool ne_test_label ( const binary& file, const wchar_t* name, uint64_t address );

	const exported* ne_test_export ( const binary& file, uint32_t ordinal );

	bool ne_test_relocations ( );

	bool ne_test_exports ( );

	bool ne_test_resources ( );

	int32_t ne_test_real ( const wchar_t* path, bool fonts, int32_t& checked );

	int32_t ne_self_test ( wchar_t* report, int32_t room );

}
