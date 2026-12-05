#include "debugger/events/faults/faults.h"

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

const wchar_t* const debugger::fault_mode_names [ 4 ] = { L"Break", L"Second chance", L"Pass", L"Handle" };

const wchar_t* debugger::fault_label ( uint32_t code ) {

	for ( const fault_name& item : fault_names ) {

		if ( item.code == code )
			return item.name;

	}

	return L"Exception";

}

debugger::fault_mode debugger::default_mode ( uint32_t code ) {

	for ( const fault_name& item : fault_names ) {

		if ( item.code == code )
			return item.mode;

	}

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

#else

debugger::fault_mode debugger::rule_for ( uint32_t code ) {

	return default_mode ( code );

}

#endif
