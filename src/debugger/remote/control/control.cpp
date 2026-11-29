#include "debugger/remote/control/control.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/stops/stops.h"
#include "debugger/remote/points/points.h"
#include "x86/decoder/decoder.h"

int32_t debugger::remote::take_order ( ) {

	return __atomic_exchange_n ( &state.pending, 0, __ATOMIC_ACQ_REL );

}

int32_t debugger::remote::peek_order ( ) {

	return __atomic_load_n ( &state.pending, __ATOMIC_ACQUIRE );

}

bool debugger::remote::resume_raw ( char kind ) {

	base::list < char > body;

	body.push ( kind );
	state.paused = false;
	forget_pages ( );

	state.wire.enter ( );

	bool ok = state.link.send ( body.data ( ), body.count ( ) );

	state.wire.leave ( );

	return ok;

}

bool debugger::remote::step_raw ( base::list < char >& reply ) {

	uint64_t registers [ 18 ];
	bool lifted = false;
	uint64_t pc = 0;

	if ( read_registers ( registers ) ) {

		pc = registers [ 16 ];

		if ( find_placed ( pc, 0 ) >= 0 ) {

			place ( 0, pc, 1, false );
			lifted = true;

		}

	}

	bool ok = resume_raw ( 's' ) && wait_stop ( reply );

	if ( lifted )
		place ( 0, pc, 1, true );

	return ok;

}

bool debugger::remote::continue_raw ( base::list < char >& reply ) {

	uint64_t registers [ 18 ];

	if ( read_registers ( registers ) && find_placed ( registers [ 16 ], 0 ) >= 0 ) {

		if ( !step_raw ( reply ) )
			return false;

		stop_info info = parse_stop ( reply );

		if ( info.exited || info.signal != 5 )
			return true;

		if ( read_registers ( registers ) && find_placed ( registers [ 16 ], 0 ) >= 0 )
			return true;

	}

	publish ( status::RUNNING, L"Running" );

	return resume_raw ( 'c' ) && wait_stop ( reply );

}

bool debugger::remote::temporary_run ( uint64_t address, const wchar_t* note, base::list < char >& reply ) {

	bool own = add_temporary ( address );

	if ( !own && find_placed ( address, 0 ) < 0 ) {

		log_line ( L"The GDB server refused a temporary breakpoint" );

		return false;

	}

	bool ok = continue_raw ( reply );

	if ( own )
		remove_temporary ( address );

	if ( !ok ) {

		fail ( L"Lost the connection to the GDB server" );

		return false;

	}

	uint64_t registers [ 18 ];
	stop_info info = parse_stop ( reply );
	bool arrived = info.stopped && read_registers ( registers ) && registers [ 16 ] == address;

	return settle ( reply, arrived ? note : nullptr );

}

bool debugger::remote::decode_at ( uint64_t pc, x86::instruction& ins ) {

	uint8_t bytes [ 16 ];

	if ( !read_raw ( pc, bytes, 16 ) )
		return false;

	return x86::decode ( bytes, 16, pc, state.wide, ins );

}

void debugger::remote::step_out ( base::list < char >& reply ) {

	for ( int32_t count = 0; count < 200000; count++ ) {

		if ( ( count & 255 ) == 0 && ( peek_order ( ) == static_cast < int32_t > ( order::PAUSE ) || peek_order ( ) == static_cast < int32_t > ( order::STOP ) ) ) {

			if ( peek_order ( ) == static_cast < int32_t > ( order::PAUSE ) )
				take_order ( );

			publish ( status::PAUSED, L"Stopped stepping out" );

			return;

		}

		uint64_t registers [ 18 ];
		x86::instruction ins;

		if ( !read_registers ( registers ) || !decode_at ( registers [ 16 ], ins ) )
			break;

		uint64_t pc = registers [ 16 ];

		if ( ins.control == x86::flow::CALL ) {

			uint64_t after = pc + ins.length;
			bool own = add_temporary ( after );
			bool ok = continue_raw ( reply );

			if ( own )
				remove_temporary ( after );

			if ( !ok ) {

				fail ( L"Lost the connection to the GDB server" );

				return;

			}

			stop_info info = parse_stop ( reply );

			if ( !info.stopped || !read_registers ( registers ) || registers [ 16 ] != after ) {

				settle ( reply, nullptr );

				return;

			}

			continue;

		}

		if ( !step_raw ( reply ) ) {

			fail ( L"Lost the connection to the GDB server" );

			return;

		}

		stop_info info = parse_stop ( reply );

		if ( ins.control == x86::flow::RETURN || !info.stopped || info.signal != 5 ) {

			settle ( reply, ins.control == x86::flow::RETURN ? L"Stepped out" : nullptr );

			return;

		}

	}

	publish ( status::PAUSED, L"Stopped stepping out" );

}

void debugger::remote::kill_target ( ) {

	base::list < char > body;
	base::list < char > answer;

	if ( state.process_id ) {

		add_text ( body, "vKill;" );
		add_hex ( body, state.process_id );

	} else {

		body.push ( 'k' );

	}

	state.wire.enter ( );
	state.link.send ( body.data ( ), body.count ( ) );
	state.link.receive ( answer, 1500 );
	state.wire.leave ( );
	finish ( L"Stopped the process", 0 );

}

void debugger::remote::obey ( int32_t value ) {

	base::list < char > reply;
	order wanted = static_cast < order > ( value );

	if ( wanted == order::PAUSE )
		return;

	if ( wanted == order::STOP ) {

		kill_target ( );

		return;

	}

	if ( wanted == order::DETACH ) {

		for ( const placed_point& item : state.placed )
			place ( item.type, item.address, item.length, false );

		state.placed.clear ( );
		exchange ( "D", reply );
		finish ( L"Detached from the remote process", 0 );

		return;

	}

	if ( wanted == order::CONTINUE ) {

		if ( !continue_raw ( reply ) ) {

			fail ( L"Lost the connection to the GDB server" );

			return;

		}

		settle ( reply, nullptr );

		return;

	}

	if ( wanted == order::RUN_TO ) {

		if ( state.run_target )
			temporary_run ( state.run_target, L"Reached the cursor", reply );

		return;

	}

	if ( wanted == order::STEP_OUT ) {

		step_out ( reply );

		return;

	}

	if ( wanted == order::STEP_OVER ) {

		uint64_t registers [ 18 ];
		x86::instruction ins;

		if ( read_registers ( registers ) && decode_at ( registers [ 16 ], ins ) && ins.control == x86::flow::CALL ) {

			temporary_run ( registers [ 16 ] + ins.length, L"Stepped", reply );

			return;

		}

	}

	if ( wanted == order::STEP_INTO || wanted == order::STEP_OVER ) {

		if ( !step_raw ( reply ) ) {

			fail ( L"Lost the connection to the GDB server" );

			return;

		}

		settle ( reply, L"Stepped" );

	}

}
