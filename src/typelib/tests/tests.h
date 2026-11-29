#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/store/store.h"
#include "typelib/report/report.h"
#include "typelib/build/build.h"
#include "typelib/cases/cases.h"

namespace typelib {

	struct test_sink {

		wchar_t* report = nullptr;
		int32_t room = 0;
		int32_t used = 0;

		void add ( const char* text );

		void add ( const wchar_t* text );

		void number ( int64_t value );

		void fixed ( double value );

	};

	int32_t self_test ( wchar_t* report, int32_t room, const wchar_t* linux_root, const wchar_t* emit_folder );

	void emit_checks ( const store& db, const char* prologue, const wchar_t* folder, const char* name, test_sink& sink );

	int32_t find_subject ( const store& db, const char* subject );

	bool run_case ( const layout_case& item, int64_t& got, report& problems );

	int32_t survive_prefixes ( const char* source, target_kind target, int32_t step );

	int32_t survive_soup ( int32_t rounds );

	int32_t round_trip ( test_sink& sink );

	int32_t check_headers ( const store& db, const header_check* checks, int32_t count, test_sink& sink );

	void describe_build ( const char* label, const store& db, const report& problems, const build_result& result, test_sink& sink );

	int32_t windows_stress ( test_sink& sink, const wchar_t* emit_folder );

	int32_t linux_stress ( const wchar_t* root, test_sink& sink, const wchar_t* emit_folder );

}
