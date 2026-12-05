#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "wire/capture/model/model.h"
#include "platform/threads/threads.h"

namespace debugger {

	struct wire_extra {

		uint64_t rva = 0;
		wire::api call = wire::api::SSL_WRITE;

	};

	constexpr int32_t wire_queue_limit = 200000;

	extern platform::lock wire_guard;

	extern bool wire_wanted;

	extern volatile long wire_serial;

	extern base::list < wire_extra > wire_extras;

	extern base::list < wire::packet > wire_out;

	extern base::list < uint32_t > wire_replay_threads;

	extern uint64_t wire_targets [ static_cast < int32_t > ( wire::api::COUNT ) ];

	extern double wire_started;

	extern int32_t wire_next;

	extern int64_t wire_dropped;

	void set_wire ( bool on, const wire_extra* extras, int32_t count );

	bool wire_capturing ( );

	void wire_settings ( bool& on, base::list < wire_extra >& extras );

	int32_t take_packets ( base::list < wire::packet >& out );

	void push_packet ( wire::packet& item );

	bool replay_thread ( uint32_t thread );

	void note_replay_thread ( uint32_t thread );

	void set_wire_target ( wire::api call, uint64_t address );

	uint64_t wire_target ( wire::api call );

	void reset_wire_queue ( );

}