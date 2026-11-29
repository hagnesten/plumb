#pragma once

#include "analysis/database/database.h"
#include "x86/printer/printer.h"

namespace analysis {

	struct real_test_names : x86::symbolizer {

		uint16_t data_segment = 0;
		uint64_t named = 0;
		const wchar_t* label = L"";

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

		bool linear ( const x86::instruction& ins, const x86::operand& item, uint64_t& out ) override;

	};

	struct real_test_ref {

		uint64_t target;
		uint64_t source;
		ref type;

	};

	extern const uint8_t real_test_code [ ];

	extern const int32_t real_test_code_size;

	extern const uint8_t real_test_data [ ];

	extern const int32_t real_test_data_size;

	extern const uint8_t real_test_pointers [ ];

	extern const int32_t real_test_pointers_size;

	extern const uint8_t real_test_wrap_tail [ ];

	extern const uint8_t real_test_wrap_head [ ];

	extern const real_test_ref real_test_refs [ ];

	extern const int32_t real_test_ref_count;

	void real_test_put ( base::list < uint8_t >& image, uint64_t at, const uint8_t* bytes, int32_t count );

	void real_test_mz ( base::list < uint8_t >& out, uint64_t image_size, uint16_t ip, uint16_t ss );

	void real_test_program ( base::list < uint8_t >& out );

	void real_test_wrapping ( base::list < uint8_t >& out );

	bool real_test_load ( loader::binary& file, database& db, const base::list < uint8_t >& bytes, const wchar_t* name );

	bool real_test_has_ref ( const database& db, uint64_t target, uint64_t source, ref type );

	bool real_test_contains ( const wchar_t* text, const wchar_t* wanted );

	bool real_test_text ( const x86::instruction& ins, x86::symbolizer* names, const wchar_t* wanted );

	bool real_test_decode_at ( const uint8_t* bytes, int32_t count, uint64_t address, uint64_t segment_base, uint64_t target );

	int32_t real_self_test ( wchar_t* report, int32_t room );

}
