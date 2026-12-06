#pragma once

#include "debugger/control/session/session.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace host {

	struct debug_symbol {

		base::text name;
		uint64_t rva = 0;
		uint64_t size = 0;

	};

	void parse_debug_symbols ( const wchar_t* text, base::list < debug_symbol >& out );

	const debug_symbol* find_debug_symbol ( const base::list < debug_symbol >& symbols, const wchar_t* name );

	const wchar_t* frame_owner ( const base::list < debug_symbol >& symbols, uint64_t base, uint64_t pc );

	bool debug_test_mode ( );

	bool remote_real_mode ( );

}