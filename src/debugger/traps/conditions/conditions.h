#pragma once

#include "base/text/text.h"
#include "base/writer/writer.h"
#include "debugger/control/session/session.h"

namespace debugger {

	struct condition_entry {

		uint64_t rva = 0;
		base::text text;

	};

	bool condition_holds ( uint64_t address, void* thread );

	void set_condition ( uint64_t rva, const wchar_t* text );

	bool parse_value ( const wchar_t*& at, uint64_t& value );

	bool test_condition ( const wchar_t* text, const uint64_t* registers, bool wide, bool& valid );

	bool test_condition ( const wchar_t* text, const uint64_t* registers, register_set set, bool wide, bool& valid );

	typedef bool ( *log_reader ) ( void* context, uint64_t address, void* out, size_t size );

	bool log_value ( const wchar_t*& at, const uint64_t* registers, register_set set, bool wide, log_reader read, void* context, uint64_t& value, int32_t depth );

	void format_log ( const wchar_t* text, const uint64_t* registers, register_set set, bool wide, log_reader read, void* context, base::writer& out );

}