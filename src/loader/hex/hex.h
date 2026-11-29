#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct hex_run {

		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct hex_record {

		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct hex_image {

		base::list < hex_run > runs;
		base::list < uint8_t > bytes;
		uint64_t entry = 0;
		bool has_entry = false;
		bool srec = false;
		int32_t records = 0;

	};

	struct hex_lines {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;

		bool space ( uint8_t value ) const;

		void skip ( );

		bool pair ( uint8_t& value );

		bool line_end ( );

	};

	struct hex_case {

		const char* text;
		bool valid;
		int32_t runs;
		uint64_t first;
		uint64_t bytes;
		uint64_t entry;

	};

	extern const hex_case hex_cases [ ];

	extern const int32_t hex_case_count;

	extern const wchar_t* const hex_vector_names [ 16 ];

	int32_t hex_nibble ( uint8_t value );

	bool hex_push_record ( hex_image& out, base::list < hex_record >& records, uint64_t address, const uint8_t* bytes, int32_t count );

	bool hex_read_intel ( hex_lines& r, hex_image& out, base::list < hex_record >& records );

	bool hex_read_motorola ( hex_lines& r, hex_image& out, base::list < hex_record >& records );

	bool hex_assemble ( hex_image& out, base::list < hex_record >& records );

	uint32_t hex_read_le32 ( const hex_image& image, uint64_t address, bool& ok );

	bool hex_inside ( const hex_image& image, uint64_t address );

	int32_t hex_cortex_vectors ( const hex_image& image );

	const wchar_t* hex_vector_name ( int32_t index, wchar_t* scratch );

	void hex_section_name ( section& item, const wchar_t* text, int32_t number );

	void hex_append ( wchar_t* report, int32_t room, int32_t& used, const char* text );

	bool hex_decode ( const uint8_t* data, uint64_t size, hex_image& out );

	bool hex_parse ( binary& file );

	int32_t hex_avr_vectors ( const binary& file );

	int32_t hex_self_test ( wchar_t* report, int32_t room );

	constexpr uint64_t hex_span_limit = 1ull << 28;

}
