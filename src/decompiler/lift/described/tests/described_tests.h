#pragma once

#include "base/types/types.h"
#include "decompiler/lift/arm32/tests/arm32_tests.h"

namespace decompiler {

	extern const uint8_t ebpf_sample_bytes [ ];

	extern const uint64_t ebpf_sample_functions [ ];

	extern const arm32_case ebpf_sample_cases [ ];

	extern const uint8_t loongarch_sample_bytes [ ];

	extern const uint64_t loongarch_sample_functions [ ];

	extern const arm32_case loongarch_sample_cases [ ];

	extern const uint8_t nios2_sample_bytes [ ];

	extern const uint64_t nios2_sample_functions [ ];

	extern const arm32_case nios2_sample_cases [ ];

	extern const uint8_t xtensa_sample_bytes [ ];

	extern const uint64_t xtensa_sample_functions [ ];

	extern const arm32_case xtensa_sample_cases [ ];

	extern const uint8_t msp430_sample_bytes [ ];

	extern const uint64_t msp430_sample_functions [ ];

	extern const arm32_case msp430_sample_cases [ ];

	extern const uint8_t superh_sample_bytes [ ];

	extern const uint64_t superh_sample_functions [ ];

	extern const arm32_case superh_sample_cases [ ];

	extern const uint8_t sparc_sample_bytes [ ];

	extern const uint64_t sparc_sample_functions [ ];

	extern const arm32_case sparc_sample_cases [ ];

	extern const uint8_t m68k_sample_bytes [ ];

	extern const uint64_t m68k_sample_functions [ ];

	extern const arm32_case m68k_sample_cases [ ];

	extern const uint8_t s390x_sample_bytes [ ];

	extern const uint64_t s390x_sample_functions [ ];

	extern const arm32_case s390x_sample_cases [ ];

	extern const uint8_t arc_sample_bytes [ ];

	extern const uint64_t arc_sample_functions [ ];

	extern const arm32_case arc_sample_cases [ ];

	extern const uint8_t v850_sample_bytes [ ];

	extern const uint64_t v850_sample_functions [ ];

	extern const arm32_case v850_sample_cases [ ];

	extern const uint8_t m32r_sample_bytes [ ];

	extern const uint64_t m32r_sample_functions [ ];

	extern const arm32_case m32r_sample_cases [ ];

	extern const uint8_t hexagon_sample_bytes [ ];

	extern const uint64_t hexagon_sample_functions [ ];

	extern const arm32_case hexagon_sample_cases [ ];

	extern const uint8_t z80_sample_bytes [ ];

	extern const uint64_t z80_sample_functions [ ];

	extern const arm32_case z80_sample_cases [ ];

	extern const uint8_t sm83_sample_bytes [ ];

	extern const uint64_t sm83_sample_functions [ ];

	extern const arm32_case sm83_sample_cases [ ];

	extern const uint8_t m6502_sample_bytes [ ];

	extern const uint64_t m6502_sample_functions [ ];

	extern const arm32_case m6502_sample_cases [ ];

	extern const uint8_t i8051_sample_bytes [ ];

	extern const uint64_t i8051_sample_functions [ ];

	extern const arm32_case i8051_sample_cases [ ];

	extern const uint8_t pic_sample_bytes [ ];

	extern const uint64_t pic_sample_functions [ ];

	extern const arm32_case pic_sample_cases [ ];

	extern const uint8_t tricore_sample_bytes [ ];

	extern const uint64_t tricore_sample_functions [ ];

	extern const arm32_case tricore_sample_cases [ ];

	extern const uint8_t avr_sample_bytes [ ];

	extern const uint64_t avr_sample_functions [ ];

	extern const arm32_case avr_sample_cases [ ];

	extern const uint8_t sparcv9_sample_bytes [ ];

	extern const uint64_t sparcv9_sample_functions [ ];

	extern const arm32_case sparcv9_sample_cases [ ];

	extern const arm32_sample described_samples [ ];

	extern const int32_t described_sample_count;

	int32_t described_self_test ( wchar_t* report, int32_t room );

}