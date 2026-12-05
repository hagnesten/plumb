#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "wire/capture/model/model.h"
#include "debugger/wire/queue/queue.h"

namespace debugger {

	struct wire_hook {

		uint64_t address = 0;
		wire::api call = wire::api::SEND;
		uint8_t original = 0;
		bool armed = false;
		bool wanted = false;

	};

	struct wire_wait {

		uint32_t thread = 0;
		uint64_t back = 0;
		uint64_t sp = 0;
		wire::api call = wire::api::RECV;
		uint64_t args [ 7 ] = { };
		uint64_t stack [ wire::packet_stack ] = { };
		int32_t depth = 0;

	};

	struct wire_trap {

		uint64_t address = 0;
		uint8_t original = 0;
		bool armed = false;
		int32_t users = 0;

	};

	struct wire_piece {

		uint64_t address = 0;
		uint32_t length = 0;

	};

	struct wire_step {

		uint32_t thread = 0;
		uint64_t address = 0;

	};

	struct wire_name {

		const char* name = nullptr;
		wire::api call = wire::api::SEND;

	};

	extern long wire_synced;

	extern int32_t wire_modules_seen;

	extern bool wire_live;

	extern base::list < wire_hook > wire_hooks;

	extern base::list < wire_wait > wire_waits;

	extern base::list < wire_trap > wire_traps;

	extern base::list < wire_step > wire_steps;

	extern base::list < wire_step > wire_skips;

	extern base::list < void* > wire_frozen;

	extern base::list < uint32_t > wire_frozen_ids;

	void wire_desired ( base::list < wire_hook >& out );

	void sync_wire ( );

	void release_wire ( );

	bool wire_original ( uint64_t address, uint8_t& value );

	bool peek_code ( uint64_t address, void* out, size_t size );

	int32_t find_wire_hook ( uint64_t address );

	int32_t find_wire_trap ( uint64_t address );

	uint64_t narrow_value ( uint64_t value );

	void wire_arguments ( const uint64_t* registers, uint64_t* args );

	int32_t wire_stack ( const uint64_t* registers, uint64_t* out, int32_t room );

	bool read_pieces ( wire::api call, const uint64_t* args, int64_t result, base::list < wire_piece >& pieces );

	void emit_packet ( wire::api call, const uint64_t* args, const uint64_t* stack, int32_t depth, uint32_t thread, int64_t result );

	bool stepping_at ( uint64_t address );

	bool frozen_thread ( uint32_t thread_id );

	bool take_skip ( uint32_t thread_id, uint64_t address );

	void rearm_wire ( uint64_t address );

	void freeze_others ( uint32_t thread_id );

	void thaw_others ( );

	void step_past ( void* thread, uint32_t thread_id, uint64_t at );

	void clear_wire_state ( );

	bool wire_hit ( uint64_t at, void* thread, uint32_t thread_id );

	bool wire_stepped ( void* thread );

	void wire_thread_gone ( uint32_t thread_id );

}