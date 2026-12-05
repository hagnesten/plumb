#pragma once

#include "debugger/wire/replay/replay.h"
#include "debugger/ptrace/calls/calls.h"
#include "wire/capture/model/model.h"
#include "platform/threads/threads.h"
#include "base/list/list.h"

namespace debugger::trace {

	struct replay_request {

		uint64_t socket = 0;
		base::list < uint8_t > bytes;

	};

	struct tls_hook {

		uint64_t address = 0;
		wire::api call = wire::api::SSL_WRITE;
		uint8_t original = 0;
		bool armed = false;

	};

	struct tls_wait {

		int32_t thread = 0;
		uint64_t back = 0;
		uint64_t sp = 0;
		uint64_t args [ 3 ] = { };
		uint64_t stack [ wire::packet_stack ] = { };
		int32_t depth = 0;
		uint8_t original = 0;

	};

	constexpr uint64_t syscall_entry_mark = static_cast < uint64_t > ( -38 );

	extern platform::lock replay_guard;

	extern base::list < replay_request > replay_queue;

	extern base::list < tls_hook > tls_hooks;

	extern base::list < tls_wait > tls_waits;

	extern long tls_synced;

	extern uint64_t tls_base;

	void sync_tls ( );

	void release_tls ( );

	bool step_over_byte ( int32_t id, uint64_t at, uint8_t original );

	void capture_buffer ( int32_t id, wire::api call, uint64_t socket, uint64_t address, uint64_t length, const uint64_t* stack, int32_t depth );

	bool tls_trap ( int32_t id );

	wire::api syscall_api ( long number );

	bool socket_descriptor ( uint64_t descriptor );

	int32_t frame_walk ( const user_registers& registers, uint64_t* out, int32_t room );

	void capture_syscall ( int32_t id, long number, const uint64_t* args, int64_t result, const user_registers& registers );

	bool inject_send ( int32_t id, const user_registers& saved, const replay_request& item );

	void syscall_stop ( int32_t id );

}