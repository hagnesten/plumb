#pragma once

#include "isa/printer/printer.h"

namespace isa {

	struct text_case {

		const char* hex;
		const wchar_t* text;

	};

	struct flow_case {

		const char* hex;
		flow control;
		uint64_t target;
		bool conditional;

	};

	struct test_report {

		text_line line;
		int32_t passed = 0;
		int32_t failed = 0;

	};

	int32_t parse_bytes ( const char* hex, uint8_t* out, int32_t room );

	void report_failure ( test_report& report, const char* hex, const wchar_t* got, const wchar_t* want );

	void run_text_cases ( const description& cpu, const text_case* cases, int32_t count, uint64_t base, test_report& report );

	void run_flow_cases ( const description& cpu, const flow_case* cases, int32_t count, uint64_t base, test_report& report );

	void run_sweep ( const description& cpu, uint64_t seed, int32_t rounds, test_report& report );

	void check_table ( const description& cpu, test_report& report );

	int32_t count_opcodes ( const description& cpu, const char* prefix );

	struct case_list {

		const text_case* cases;
		int32_t count;

	};

	void cover_opcodes ( const description& cpu, const case_list* lists, int32_t list_count, const char* prefix, int32_t expected, test_report& report );

	void finish ( test_report& report, const wchar_t* label );

}
