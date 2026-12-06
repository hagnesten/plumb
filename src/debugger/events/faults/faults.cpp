#include "debugger/events/faults/faults.h"

#if defined ( __linux__ )

const debugger::fault_name debugger::fault_names [ fault_name_count ] = {

	{ 11, L"SIGSEGV: invalid memory access", fault_mode::BREAK },
	{ 7, L"SIGBUS: bus error", fault_mode::BREAK },
	{ 4, L"SIGILL: illegal instruction", fault_mode::BREAK },
	{ 8, L"SIGFPE: arithmetic error", fault_mode::BREAK },
	{ 6, L"SIGABRT: abort", fault_mode::BREAK },
	{ 31, L"SIGSYS: bad system call", fault_mode::BREAK },
	{ 13, L"SIGPIPE: broken pipe", fault_mode::SECOND_CHANCE },
	{ 2, L"SIGINT: interrupt", fault_mode::SECOND_CHANCE },
	{ 15, L"SIGTERM: terminate", fault_mode::SECOND_CHANCE },
	{ 1, L"SIGHUP: hangup", fault_mode::SECOND_CHANCE },
	{ 3, L"SIGQUIT: quit", fault_mode::SECOND_CHANCE },
	{ 10, L"SIGUSR1: user signal 1", fault_mode::PASS },
	{ 12, L"SIGUSR2: user signal 2", fault_mode::PASS },
	{ 14, L"SIGALRM: timer", fault_mode::PASS },
	{ 17, L"SIGCHLD: child changed", fault_mode::PASS },
	{ 28, L"SIGWINCH: window resized", fault_mode::PASS },

};

const bool debugger::fault_codes_are_signals = true;

#else

const debugger::fault_name debugger::fault_names [ fault_name_count ] = {

	{ 0xC0000005u, L"Access violation", fault_mode::BREAK },
	{ 0xC0000006u, L"In-page error", fault_mode::BREAK },
	{ 0xC000001Du, L"Illegal instruction", fault_mode::BREAK },
	{ 0xC0000096u, L"Privileged instruction", fault_mode::BREAK },
	{ 0xC0000094u, L"Integer divide by zero", fault_mode::BREAK },
	{ 0xC0000095u, L"Integer overflow", fault_mode::BREAK },
	{ 0xC000008Eu, L"Float divide by zero", fault_mode::BREAK },
	{ 0xC0000091u, L"Float overflow", fault_mode::BREAK },
	{ 0xC000008Cu, L"Array bounds exceeded", fault_mode::BREAK },
	{ 0xC00000FDu, L"Stack overflow", fault_mode::BREAK },
	{ 0xC0000409u, L"Stack buffer overrun", fault_mode::BREAK },
	{ 0x80000001u, L"Guard page", fault_mode::SECOND_CHANCE },
	{ 0xE06D7363u, L"C++ exception", fault_mode::SECOND_CHANCE },
	{ 0x406D1388u, L"Thread name", fault_mode::PASS },
	{ 0x40010006u, L"Debug print", fault_mode::PASS },
	{ 0x4001000Au, L"Debug print (wide)", fault_mode::PASS },

};

const bool debugger::fault_codes_are_signals = false;

#endif

const wchar_t* const debugger::fault_mode_names [ 4 ] = { L"Break", L"Second chance", L"Pass", L"Handle" };

const wchar_t* debugger::fault_label ( uint32_t code ) {

	for ( const fault_name& item : fault_names ) {

		if ( item.code == code )
			return item.name;

	}

	return fault_codes_are_signals ? L"Signal" : L"Exception";

}

debugger::fault_mode debugger::default_mode ( uint32_t code ) {

	for ( const fault_name& item : fault_names ) {

		if ( item.code == code )
			return item.mode;

	}

	if ( fault_codes_are_signals )
		return code >= 34 ? fault_mode::PASS : fault_mode::SECOND_CHANCE;

	return fault_mode::BREAK;

}

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include <windows.h>

debugger::fault_mode debugger::rule_for ( uint32_t code ) {

	fault_mode mode = default_mode ( code );

	AcquireSRWLockShared ( &lock );

	for ( const exception_rule& item : fault_rules ) {

		if ( item.code == code )
			mode = item.mode;

	}

	ReleaseSRWLockShared ( &lock );

	return mode;

}

void debugger::set_exception_rules ( const exception_rule* rules, int32_t count ) {

	AcquireSRWLockExclusive ( &lock );
	fault_rules.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		fault_rules.push ( rules [ i ] );

	ReleaseSRWLockExclusive ( &lock );

}

#elif !defined ( __linux__ )

debugger::fault_mode debugger::rule_for ( uint32_t code ) {

	return default_mode ( code );

}

#endif