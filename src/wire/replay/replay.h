#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace wire {

	constexpr int32_t replay_reply_room = 1024;

	constexpr int32_t replay_wait_ms = 1500;

	struct replay_job {

		char host [ 64 ] = { };
		uint16_t port = 0;
		base::list < uint8_t > frame;
		base::list < uint8_t > reply;
		volatile int32_t state = 0;
		bool connected = false;
		bool sent = false;
		bool closed = false;

	};

	uint32_t replay_body ( void* argument );

	bool start_replay ( replay_job& job, const char* host, uint16_t port, const uint8_t* frame, int32_t size );

	bool parse_target ( const wchar_t* text, char* host, int32_t room, uint16_t& port );

}