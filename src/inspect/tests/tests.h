#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "gauge/tests/tests.h"
#include "inspect/report/report.h"

namespace inspect {

	void verify ( gauge::test_tally& tally, bool ok, const wchar_t* what );

	bool report_has ( const info_report& report, const wchar_t* name, row_kind kind );

	void build_test_pe ( base::list < uint8_t >& out, bool rich );

	void test_basics ( gauge::test_tally& tally );

	void test_der ( gauge::test_tally& tally );

	void test_pe ( gauge::test_tally& tally );

	void test_elf ( gauge::test_tally& tally );

	void test_rules ( gauge::test_tally& tally );

	int32_t self_test ( wchar_t* report, int32_t room );

}
