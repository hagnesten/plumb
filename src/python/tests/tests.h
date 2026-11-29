#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/host/host.h"
#include "python/interpreter/interpreter.h"

namespace python {

	struct test_case {

		const wchar_t* name;
		const wchar_t* source;
		const wchar_t* expected;

	};

	struct test_name {

		uint64_t address = 0;
		base::list < wchar_t > text;

	};

	struct test_host : host {

		base::list < wchar_t > output;
		base::list < test_name > names;
		base::list < uint8_t > image;
		uint64_t image_start = 0x140001000ull;
		const wchar_t* last_failure = nullptr;

		test_host ( );

		void print ( const wchar_t* text, int32_t length ) override;

		bool disassemble ( uint64_t address, int32_t count, base::list < wchar_t >& out ) override;

		bool decompile ( uint64_t address, base::list < wchar_t >& out ) override;

		bool functions ( base::list < uint64_t >& out ) override;

		bool name ( uint64_t address, base::list < wchar_t >& out ) override;

		bool set_name ( uint64_t address, const wchar_t* name ) override;

		bool read_bytes ( uint64_t address, int32_t size, base::list < uint8_t >& out ) override;

		bool refs_to ( uint64_t address, base::list < uint64_t >& out ) override;

		bool refs_from ( uint64_t address, base::list < uint64_t >& out ) override;

		bool here ( uint64_t& out ) override;

		bool call ( interpreter& owner, const wchar_t* name, const value* args, int32_t count, value& result, bool& known ) override;

		const wchar_t* failure ( ) override;

	};

	extern const test_case test_cases [ ];

	extern const int32_t test_case_count;

	bool run_case ( const wchar_t* source, base::list < wchar_t >& output, int64_t step_limit, int64_t* objects_left, mode which );

	const wchar_t* mode_name ( mode which );

	int32_t run_suite ( mode which, base::list < wchar_t >& text );

	int32_t self_test ( wchar_t* report, int32_t room );

	int32_t self_test ( wchar_t* report, int32_t room, mode which );

}
