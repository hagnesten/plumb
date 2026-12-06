#include "debugger/remote/control/control.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/stops/stops.h"
#include "debugger/remote/points/points.h"
#include "x86/decoder/decoder.h"
#include "arm64/decoder/decoder.h"
#include "arm32/decoder/decoder.h"
#include "riscv/decoder/decoder.h"
#include "mips/decoder/decoder.h"
#include "ppc/decoder/decoder.h"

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

	uint64_t registers [ register_room ];
	bool lifted = false;
	uint64_t pc = 0;
	int32_t length = 1;

	if ( read_registers ( registers ) ) {

		pc = registers [ pc_slot ( ) ];

		int32_t slot = find_placed ( pc, 0 );

		if ( slot >= 0 ) {

			length = state.placed [ static_cast < size_t > ( slot ) ].length;
			place ( 0, pc, length, false );
			lifted = true;

		}

	}

	bool ok = resume_raw ( 's' ) && wait_stop ( reply );

	if ( lifted )
		place ( 0, pc, length, true );

	return ok;

}

bool debugger::remote::continue_raw ( base::list < char >& reply ) {

	uint64_t registers [ register_room ];

	if ( read_registers ( registers ) && find_placed ( registers [ pc_slot ( ) ], 0 ) >= 0 ) {

		if ( !step_raw ( reply ) )
			return false;

		stop_info info = parse_stop ( reply );

		if ( info.exited || info.signal != 5 )
			return true;

		if ( read_registers ( registers ) && find_placed ( registers [ pc_slot ( ) ], 0 ) >= 0 )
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

	uint64_t registers [ register_room ];
	stop_info info = parse_stop ( reply );
	bool arrived = info.stopped && read_registers ( registers ) && registers [ pc_slot ( ) ] == address;

	return settle ( reply, arrived ? note : nullptr );

}

bool debugger::remote::thumb_now ( ) {

	if ( state.set != register_set::ARM )
		return false;

	uint64_t registers [ register_room ];

	return read_registers ( registers ) && ( registers [ 16 ] & 0x20 );

}

bool debugger::remote::classify_at ( uint64_t pc, step_shape& out ) {

	uint8_t bytes [ 16 ];

	out = step_shape ( );

	if ( !read_raw ( pc, bytes, 16 ) )
		return false;

	switch ( state.set ) {

		case register_set::ARM64: {

			arm64::instruction ins;

			if ( !arm64::decode ( bytes, 16, pc, ins ) )
				return false;

			out.kind = ins.control == arm64::flow::CALL ? step_kind::CALL : ( ins.control == arm64::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = 4;
			out.after = pc + 4;

			return true;

		}

		case register_set::ARM: {

			arm32::instruction ins;

			if ( !arm32::decode ( bytes, 16, pc, thumb_now ( ) ? arm32::mode::THUMB : arm32::mode::ARM, ins ) )
				return false;

			out.kind = ins.control == arm32::flow::CALL ? step_kind::CALL : ( ins.control == arm32::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = ins.length;
			out.after = pc + ins.length;

			return true;

		}

		case register_set::RISCV: {

			riscv::instruction ins;

			if ( !riscv::decode ( bytes, 16, pc, ins, state.wide ? 64 : 32 ) )
				return false;

			out.kind = ins.control == riscv::flow::CALL ? step_kind::CALL : ( ins.control == riscv::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = ins.length;
			out.after = pc + ins.length;

			return true;

		}

		case register_set::MIPS: {

			mips::instruction ins;
			mips::variant mode;

			mode.wide = state.wide;
			mode.big = state.big;

			if ( !mips::decode ( bytes, 16, pc, ins, mode ) )
				return false;

			out.kind = ins.control == mips::flow::CALL ? step_kind::CALL : ( ins.control == mips::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = 4;
			out.after = ins.resume ( );

			return true;

		}

		case register_set::PPC: {

			ppc::instruction ins;
			ppc::variant mode;

			mode.wide = state.wide;
			mode.big = state.big;

			if ( !ppc::decode ( bytes, 16, pc, ins, mode ) )
				return false;

			out.kind = ins.control == ppc::flow::CALL ? step_kind::CALL : ( ins.control == ppc::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = 4;
			out.after = pc + 4;

			return true;

		}

		default: {

			x86::instruction ins;

			if ( !x86::decode ( bytes, 16, pc, state.wide, ins ) )
				return false;

			out.kind = ins.control == x86::flow::CALL ? step_kind::CALL : ( ins.control == x86::flow::RETURN ? step_kind::RETURN : step_kind::OTHER );
			out.length = ins.length;
			out.after = pc + ins.length;

			return true;

		}

	}

}

int32_t debugger::remote::breakpoint_kind ( uint64_t address ) {

	switch ( state.set ) {

		case register_set::X86:
			return 1;

		case register_set::ARM:
			return thumb_now ( ) ? 2 : 4;

		case register_set::RISCV: {

			step_shape shape;

			return classify_at ( address, shape ) && shape.length == 2 ? 2 : 4;

		}

		default:
			return 4;

	}

}

void debugger::remote::step_out ( base::list < char >& reply ) {

	for ( int32_t count = 0; count < 200000; count++ ) {

		if ( ( count & 255 ) == 0 && ( peek_order ( ) == static_cast < int32_t > ( order::PAUSE ) || peek_order ( ) == static_cast < int32_t > ( order::STOP ) ) ) {

			if ( peek_order ( ) == static_cast < int32_t > ( order::PAUSE ) )
				take_order ( );

			publish ( status::PAUSED, L"Stopped stepping out" );

			return;

		}

		uint64_t registers [ register_room ];
		step_shape shape;

		if ( !read_registers ( registers ) || !classify_at ( registers [ pc_slot ( ) ], shape ) )
			break;

		if ( shape.kind == step_kind::CALL ) {

			uint64_t after = shape.after;
			bool own = add_temporary ( after );
			bool ok = continue_raw ( reply );

			if ( own )
				remove_temporary ( after );

			if ( !ok ) {

				fail ( L"Lost the connection to the GDB server" );

				return;

			}

			stop_info info = parse_stop ( reply );

			if ( !info.stopped || !read_registers ( registers ) || registers [ pc_slot ( ) ] != after ) {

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

		if ( shape.kind == step_kind::RETURN || !info.stopped || info.signal != 5 ) {

			settle ( reply, shape.kind == step_kind::RETURN ? L"Stepped out" : nullptr );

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

		uint64_t registers [ register_room ];
		step_shape shape;

		if ( read_registers ( registers ) && classify_at ( registers [ pc_slot ( ) ], shape ) && shape.kind == step_kind::CALL ) {

			temporary_run ( shape.after, L"Stepped", reply );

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