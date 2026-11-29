#include "debugger/ptrace/ptrace.h"

#if defined ( __linux__ )

#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

namespace {

	const wchar_t* pending_note = L"Debugging Linux programs isn't available yet. Static analysis and the decompiler work fully.";
	bool note_taken = false;

}

const wchar_t* const debugger::names64 [ ] = { L"rax", L"rbx", L"rcx", L"rdx", L"rsi", L"rdi", L"rbp", L"rsp", L"r8", L"r9", L"r10", L"r11", L"r12", L"r13", L"r14", L"r15", L"rip", L"rflags" };

const wchar_t* const debugger::names32 [ ] = { L"eax", L"ebx", L"ecx", L"edx", L"esi", L"edi", L"ebp", L"esp", L"", L"", L"", L"", L"", L"", L"", L"", L"eip", L"eflags" };

const wchar_t* debugger::register_name ( int32_t index, bool wide ) {

	if ( index < 0 || index >= 18 )
		return L"";

	return wide ? names64 [ index ] : names32 [ index ];

}

int32_t debugger::processes ( base::list < process_entry >& out ) {

	out.clear ( );

	for ( uint32_t id = 1; id < 65536 && out.count ( ) < 4096; id++ ) {

		base::writer path;

		path.add ( L"/proc/" ).number ( static_cast < int64_t > ( id ) ).add ( L"/comm" );

		int64_t file = platform::open_read ( path.text ( ) );

		if ( file == platform::no_file )
			continue;

		char name [ 260 ] = { };
		int64_t got = platform::read_some ( file, name, sizeof ( name ) - 1 );

		platform::close ( file );

		process_entry& item = out.emplace ( );

		item.id = id;

		for ( int64_t i = 0; i < got && i < 259 && name [ i ] && name [ i ] != '\n'; i++ )
			item.name [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( name [ i ] ) );

	}

	return out.count ( );

}

bool debugger::start ( const wchar_t*, const wchar_t*, const wchar_t*, uint64_t, bool ) {

	note_taken = false;

	return false;

}

bool debugger::attach ( uint32_t, const wchar_t*, uint64_t, bool ) {

	note_taken = false;

	return false;

}

void debugger::send ( order ) {

}

void debugger::run_to ( uint64_t ) {

}

debugger::snapshot debugger::read ( ) {

	snapshot result;

	result.state = status::IDLE;
	base::copy_text ( pending_note, result.note, 200 );

	return result;

}

bool debugger::active ( ) {

	return false;

}

bool debugger::take_log ( wchar_t* out, int32_t room ) {

	if ( note_taken ) {

		if ( room > 0 )
			out [ 0 ] = 0;

		return false;

	}

	note_taken = true;
	base::copy_text ( pending_note, out, room );

	return true;

}

bool debugger::peek ( uint64_t, void*, size_t ) {

	return false;

}

bool debugger::poke ( uint64_t, const void*, size_t ) {

	return false;

}

int32_t debugger::modules ( base::list < module_info >& out ) {

	out.clear ( );

	return 0;

}

void debugger::set_breakpoints ( const uint64_t*, int32_t ) {

}

void debugger::set_condition ( uint64_t, const wchar_t* ) {

}

bool debugger::test_condition ( const wchar_t*, const uint64_t*, bool, bool& valid ) {

	valid = false;

	return false;

}

void debugger::set_coverage ( const uint64_t*, int32_t ) {

}

int32_t debugger::take_coverage ( base::list < uint64_t >& out ) {

	out.clear ( );

	return 0;

}

void debugger::set_hardware ( const hardware_point*, int32_t ) {

}

#endif
