#include "debugger/target/slots/slots.h"
#include "debugger/target/registers/registers.h"
#include "base/strings/strings.h"

const wchar_t* const debugger::gdb_names64 [ 18 ] = { L"RAX", L"RBX", L"RCX", L"RDX", L"RSI", L"RDI", L"RBP", L"RSP", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15", L"RIP", L"RFLAGS" };

const wchar_t* const debugger::gdb_names32 [ 10 ] = { L"EAX", L"ECX", L"EDX", L"EBX", L"ESP", L"EBP", L"ESI", L"EDI", L"EIP", L"EFLAGS" };

const wchar_t* const debugger::arm64_register_names [ 34 ] = { L"X0", L"X1", L"X2", L"X3", L"X4", L"X5", L"X6", L"X7", L"X8", L"X9", L"X10", L"X11", L"X12", L"X13", L"X14", L"X15", L"X16", L"X17", L"X18", L"X19", L"X20", L"X21", L"X22", L"X23", L"X24", L"X25", L"X26", L"X27", L"X28", L"X29", L"X30", L"SP", L"PC", L"CPSR" };

const wchar_t* const debugger::arm_register_names [ 17 ] = { L"R0", L"R1", L"R2", L"R3", L"R4", L"R5", L"R6", L"R7", L"R8", L"R9", L"R10", L"R11", L"R12", L"SP", L"LR", L"PC", L"CPSR" };

const wchar_t* const debugger::riscv_register_names [ 33 ] = { L"ZERO", L"RA", L"SP", L"GP", L"TP", L"T0", L"T1", L"T2", L"FP", L"S1", L"A0", L"A1", L"A2", L"A3", L"A4", L"A5", L"A6", L"A7", L"S2", L"S3", L"S4", L"S5", L"S6", L"S7", L"S8", L"S9", L"S10", L"S11", L"T3", L"T4", L"T5", L"T6", L"PC" };

const wchar_t* const debugger::ppc_register_names [ 38 ] = { L"R0", L"R1", L"R2", L"R3", L"R4", L"R5", L"R6", L"R7", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15", L"R16", L"R17", L"R18", L"R19", L"R20", L"R21", L"R22", L"R23", L"R24", L"R25", L"R26", L"R27", L"R28", L"R29", L"R30", L"R31", L"PC", L"MSR", L"CR", L"LR", L"CTR", L"XER" };

const wchar_t* const debugger::mips_register_names [ 38 ] = { L"R0", L"R1", L"R2", L"R3", L"R4", L"R5", L"R6", L"R7", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15", L"R16", L"R17", L"R18", L"R19", L"R20", L"R21", L"R22", L"R23", L"R24", L"R25", L"R26", L"R27", L"R28", L"R29", L"R30", L"R31", L"STATUS", L"LO", L"HI", L"BADVADDR", L"CAUSE", L"PC" };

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

int32_t debugger::set_register_rows ( register_set set, bool wide ) {

	switch ( set ) {

		case register_set::ARM64: return 34;
		case register_set::ARM: return 17;
		case register_set::RISCV: return 33;
		case register_set::MIPS: return 38;
		case register_set::PPC: return 38;
		default: return wide ? 18 : 10;

	}

}

int32_t debugger::set_register_index ( register_set set, bool wide, int32_t row ) {

	if ( set == register_set::X86 && !wide )
		return row < 8 ? row : row + 8;

	return row;

}

const wchar_t* debugger::set_register_name ( register_set set, bool wide, int32_t slot ) {

	if ( slot < 0 || slot >= register_room )
		return L"";

	switch ( set ) {

		case register_set::ARM64: return slot < 34 ? arm64_register_names [ slot ] : L"";
		case register_set::ARM: return slot < 17 ? arm_register_names [ slot ] : L"";
		case register_set::RISCV: return slot < 33 ? riscv_register_names [ slot ] : L"";
		case register_set::MIPS: return slot < 38 ? mips_register_names [ slot ] : L"";
		case register_set::PPC: return slot < 38 ? ppc_register_names [ slot ] : L"";
		default: return slot < 18 ? register_name ( slot, wide ) : L"";

	}

}

int32_t debugger::set_register_find ( register_set set, bool wide, const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return -1;

	for ( int32_t slot = 0; slot < register_room; slot++ ) {

		const wchar_t* label = set_register_name ( set, wide, slot );

		if ( label [ 0 ] && base::compare_folded ( label, name ) == 0 )
			return slot;

	}

	if ( set == register_set::RISCV && ( name [ 0 ] == L'x' || name [ 0 ] == L'X' ) && name [ 1 ] >= L'0' && name [ 1 ] <= L'9' ) {

		int32_t number = 0;

		for ( const wchar_t* at = name + 1; *at >= L'0' && *at <= L'9'; at++ )
			number = number * 10 + static_cast < int32_t > ( *at - L'0' );

		return number < 32 ? number : -1;

	}

	if ( set == register_set::RISCV && base::compare_folded ( name, L"s0" ) == 0 )
		return 8;

	if ( set == register_set::ARM && base::compare_folded ( name, L"r13" ) == 0 )
		return 13;

	if ( set == register_set::ARM && base::compare_folded ( name, L"r14" ) == 0 )
		return 14;

	if ( set == register_set::ARM && base::compare_folded ( name, L"r15" ) == 0 )
		return 15;

	if ( set == register_set::PPC && base::compare_folded ( name, L"sp" ) == 0 )
		return 1;

	if ( set == register_set::MIPS && base::compare_folded ( name, L"sr" ) == 0 )
		return 32;

	if ( set == register_set::MIPS && base::compare_folded ( name, L"sp" ) == 0 )
		return 29;

	if ( set == register_set::MIPS && base::compare_folded ( name, L"ra" ) == 0 )
		return 31;

	return -1;

}

int32_t debugger::set_stack_slot ( register_set set, bool wide ) {

	switch ( set ) {

		case register_set::ARM64: return 31;
		case register_set::ARM: return 13;
		case register_set::RISCV: return 2;
		case register_set::MIPS: return 29;
		case register_set::PPC: return 1;
		default: return stack_slot ( wide );

	}

}

int32_t debugger::set_program_slot ( register_set set, bool wide ) {

	switch ( set ) {

		case register_set::ARM64: return 32;
		case register_set::ARM: return 15;
		case register_set::RISCV: return 32;
		case register_set::MIPS: return 37;
		case register_set::PPC: return 32;
		default: return program_slot ( wide );

	}

}

int32_t debugger::snapshot_rows ( const snapshot& value ) {

	return set_register_rows ( value.set, value.wide );

}

int32_t debugger::snapshot_index ( const snapshot& value, int32_t row ) {

	return set_register_index ( value.set, value.wide, row );

}

const wchar_t* debugger::snapshot_register_name ( const snapshot& value, int32_t slot ) {

	return set_register_name ( value.set, value.wide, slot );

}

int32_t debugger::snapshot_register_find ( const snapshot& value, const wchar_t* name ) {

	return set_register_find ( value.set, value.wide, name );

}