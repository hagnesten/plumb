#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace wire {

	enum class api : uint8_t {

		SEND,
		RECV,
		SENDTO,
		RECVFROM,
		WSA_SEND,
		WSA_RECV,
		SSL_WRITE,
		SSL_READ,
		ENCRYPT,
		DECRYPT,
		WRITE,
		READ,
		SENDMSG,
		RECVMSG,
		COUNT,

	};

	constexpr int32_t packet_stack = 16;

	constexpr int32_t packet_limit = 1 << 20;

	struct packet {

		int32_t serial = 0;
		api call = api::SEND;
		bool outgoing = true;
		bool replayed = false;
		bool truncated = false;
		uint64_t socket = 0;
		double time = 0.0;
		uint32_t thread = 0;
		uint64_t buffer = 0;
		uint64_t stack [ packet_stack ] = { };
		int32_t depth = 0;
		base::list < uint8_t > bytes;
		base::list < uint64_t > writers;
		base::list < base::text > places;
		base::list < base::text > sources;

	};

	struct capture {

		base::text name;
		base::list < packet > packets;

	};

	const wchar_t* api_name ( api call );

	bool api_outgoing ( api call );

	bool api_plaintext ( api call );

	int32_t find_api ( const wchar_t* name );

}