#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "debugger/taps/invoke/invoke.h"

namespace debugger {

	struct call_line {

		base::text function;
		uint32_t thread = 0;
		base::list < base::text > arguments;

	};

	struct prototype_parts {

		base::text name;
		base::text result;
		int32_t count = 0;
		base::text types [ call_argument_limit ];
		base::text names [ call_argument_limit ];

	};

	bool split_call_line ( const wchar_t* text, call_line& out, base::text& why );

	bool split_prototype ( const wchar_t* prototype, prototype_parts& out );

	bool build_argument ( const wchar_t* token, const wchar_t* type, call_argument& out, base::text& why );

	bool real_result_type ( const wchar_t* result, bool& single );

	void format_call_result ( const call_report& report, bool real, bool single, base::writer& out );

	void format_call_arguments ( const call_request& request, const prototype_parts* parts, base::writer& out );

}