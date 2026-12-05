#pragma once

#include "isa/testing/testing.h"
#include "isa/assembler/assembler.h"

namespace isa {

	struct roundtrip_result {

		int32_t decoded = 0;
		int32_t assembled = 0;
		int32_t mismatched = 0;
		int32_t unassembled = 0;

	};

	void narrow_text ( const wchar_t* text, char* out, int32_t room );

	bool roundtrip_one ( const description& cpu, const uint8_t* bytes, size_t size, uint64_t address, roundtrip_result& result, test_report& report );

	void run_roundtrip ( const description& cpu, uint64_t seed, int32_t rounds, test_report& report, roundtrip_result& result );

}