#pragma once

#include "decompiler/output/output.h"
#include "loader/clr/metadata/metadata.h"

namespace decompiler::managed {

	struct sample_case {

		const char* type;
		const char* method;
		const wchar_t* expected;

	};

	extern const sample_case sample_cases [ 25 ];

	struct real_case {

		uint64_t bits;
		bool single;
		const wchar_t* text;

	};

	extern const real_case real_cases [ 12 ];

	extern const sample_case corpus_cases [ ];

	extern const int32_t corpus_case_count;

	bool write_bytes ( wchar_t* path, int32_t room, const wchar_t* name, const uint8_t* bytes, uint64_t size );

	bool write_sample ( wchar_t* path, int32_t room );

	int32_t find_method ( const loader::clr::model& source, const char* type, const char* method );

	int32_t find_type ( const loader::clr::model& source, const char* type );

	void flatten ( const result& code, base::list < wchar_t >& out );

	int32_t self_test ( wchar_t* report, int32_t room );

}
