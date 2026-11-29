#include "debugger/target/slots/slots.h"
#include "debugger/target/registers/registers.h"
#include "base/strings/strings.h"

const wchar_t* const debugger::gdb_names64 [ 18 ] = { L"RAX", L"RBX", L"RCX", L"RDX", L"RSI", L"RDI", L"RBP", L"RSP", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15", L"RIP", L"RFLAGS" };

const wchar_t* const debugger::gdb_names32 [ 10 ] = { L"EAX", L"ECX", L"EDX", L"EBX", L"ESP", L"EBP", L"ESI", L"EDI", L"EIP", L"EFLAGS" };

int32_t debugger::register_slot ( const wchar_t* name, bool wide ) {

	for ( int32_t i = 0; i < 18; i++ ) {

		if ( base::same_text ( register_name ( i, wide ), name ) )
			return i;

	}

	return -1;

}

int32_t debugger::stack_slot ( bool wide ) {

	int32_t slot = register_slot ( wide ? L"RSP" : L"ESP", wide );

	return slot >= 0 ? slot : 7;

}

int32_t debugger::program_slot ( bool wide ) {

	int32_t slot = register_slot ( wide ? L"RIP" : L"EIP", wide );

	return slot >= 0 ? slot : 16;

}
