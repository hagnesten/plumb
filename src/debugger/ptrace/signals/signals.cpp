#include "debugger/ptrace/signals/signals.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/events/faults/faults.h"

bool debugger::trace::ends_program ( int32_t number ) {

	switch ( number ) {

		case SIGNAL_CHILD:
		case SIGNAL_CONTINUE:
		case SIGNAL_STOP:
		case 20:
		case 21:
		case 22:
		case 23:
		case 28:
			return false;

		default:
			return number > 0;

	}

}

bool debugger::trace::program_catches ( int32_t process, int32_t number ) {

	if ( number <= 0 || number > 64 )
		return false;

	char text [ 4096 ];

	if ( read_proc ( process, "status", text, 4096 ) <= 0 )
		return false;

	const char* key = "SigCgt:";

	for ( const char* at = text; *at; at++ ) {

		int32_t i = 0;

		while ( key [ i ] && at [ i ] == key [ i ] )
			i++;

		if ( key [ i ] )
			continue;

		at += i;

		while ( *at == ' ' || *at == '\t' )
			at++;

		uint64_t mask = hex_field ( at );

		return ( mask >> ( number - 1 ) ) & 1;

	}

	return false;

}

debugger::trace::signal_action debugger::trace::action_for ( int32_t number ) {

	switch ( rule_for ( static_cast < uint32_t > ( number ) ) ) {

		case fault_mode::BREAK:
			return signal_action::BREAK;

		case fault_mode::HANDLE:
			return signal_action::SWALLOW;

		case fault_mode::SECOND_CHANCE:
			return ends_program ( number ) && !program_catches ( inferior.process, number ) ? signal_action::BREAK : signal_action::PASS;

		default:
			return signal_action::PASS;

	}

}

int32_t debugger::trace::deliverable ( int32_t number ) {

	if ( number <= 0 || number == SIGNAL_TRAP || number == SIGNAL_STOP )
		return 0;

	return rule_for ( static_cast < uint32_t > ( number ) ) == fault_mode::HANDLE ? 0 : number;

}

debugger::fault_mode debugger::rule_for ( uint32_t code ) {

	fault_mode mode = default_mode ( code );

	trace::bridge.guard.enter_shared ( );

	for ( const exception_rule& item : trace::bridge.rules ) {

		if ( item.code == code )
			mode = item.mode;

	}

	trace::bridge.guard.leave_shared ( );

	return mode;

}

void debugger::set_exception_rules ( const exception_rule* rules, int32_t count ) {

	trace::bridge.guard.enter ( );
	trace::bridge.rules.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		trace::bridge.rules.push ( rules [ i ] );

	trace::bridge.guard.leave ( );

}

#endif