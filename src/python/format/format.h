#pragma once

#include "python/interpreter/interpreter.h"

namespace python {

	struct format_spec {

		wchar_t fill = L' ';
		wchar_t align = 0;
		wchar_t sign = L'-';
		bool alternate = false;
		bool zero = false;
		int32_t width = -1;
		wchar_t grouping = 0;
		int32_t precision = -1;
		wchar_t type = 0;

	};

	bool parse_spec ( const wchar_t* text, int32_t length, format_spec& out );

	void pad_text ( const wchar_t* body, int32_t length, const format_spec& spec, wchar_t fallback, base::list < wchar_t >& out );

	void append_text ( base::list < wchar_t >& out, const wchar_t* text, int32_t length = -1 );

	void append_integer ( base::list < wchar_t >& out, int64_t number );

	void quote_text ( const str_object* text, base::list < wchar_t >& out );

	void group_digits ( base::list < wchar_t >& digits, wchar_t separator, int32_t every );

}
