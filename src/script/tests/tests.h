#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "script/host/host.h"

namespace script {

	struct capture_host : host {

		base::list < wchar_t > output;

		bool call ( engine& owner, const wchar_t* name, const value* args, int32_t count, value& result ) override;

		void print ( const wchar_t* text ) override;

		bool read_file ( const wchar_t* path, const wchar_t* from, base::list < wchar_t >& source, base::writer& resolved ) override;

	};

	struct script_case {

		const wchar_t* name;
		const wchar_t* source;
		const wchar_t* expected;

	};

	constexpr int32_t clike_case_count = 10;

	extern const script_case clike_cases [ clike_case_count ];

	bool run_case ( const wchar_t* source, bool jit, base::list < wchar_t >& output, base::writer& problem, bool echo = false, bool* compiled = nullptr );

	int32_t self_test ( wchar_t* report, int32_t room );

}