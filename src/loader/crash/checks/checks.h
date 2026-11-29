#pragma once

#include "loader/minidump/tests/tests.h"
#include "loader/core/tests/tests.h"

namespace loader {

	struct crash_check_range {

		uint64_t address = 0;
		const crash_bytes* bytes = nullptr;

	};

	struct crash_check_module {

		uint64_t base = 0;
		uint32_t size = 0;
		const wchar_t* name = nullptr;

	};

	void crash_check_dump ( crash_bytes& result, uint16_t architecture, const crash_bytes& context, const crash_check_range* ranges, int32_t range_count, const crash_check_module* modules, int32_t module_count );

	void crash_check_core32 ( crash_bytes& result, uint16_t machine_code, const crash_bytes& notes, const core_segment* segments, int32_t count );

	void crash_check_note ( crash_bytes& out, const char* owner, uint32_t type, const crash_bytes& data );

	void crash_check_pe ( crash_bytes& out, uint16_t machine_code, uint32_t exception_rva, uint32_t exception_size );

	bool crash_check_open ( const crash_bytes& source, const wchar_t* label, binary& file );

	void crash_check_spans ( crash_report& report );

	void crash_check_core_layouts ( crash_report& report );

	void crash_check_core_vectors ( crash_report& report );

	void crash_check_dump_vectors ( crash_report& report );

	void crash_check_x64_unwind ( crash_report& report );

	void crash_check_arm64_unwind ( crash_report& report );

	void crash_check_cfi ( crash_report& report );

	void crash_check_chain ( crash_report& report );

	void crash_check_labels ( crash_report& report );

	void crash_check_splice ( crash_report& report );

	int32_t crash_self_test ( wchar_t* report, int32_t room );

}
