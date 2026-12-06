#pragma once

#include "wire/capture/model/model.h"
#include "wire/decode/framing/framing.h"

namespace wire {

	constexpr int32_t field_scan_bytes = 8;

	constexpr int32_t type_limit = 64;

	struct field_guess {

		bool found = false;
		int32_t offset = 0;
		int32_t size = 0;
		bool big = false;
		int32_t percent = 0;
		bool inclusive = true;

	};

	struct type_site {

		uint64_t address = 0;
		int32_t count = 0;

	};

	struct message_type {

		uint64_t opcode = 0;
		int32_t count = 0;
		int32_t min_size = 0;
		int32_t max_size = 0;
		int32_t first_packet = -1;
		base::list < type_site > senders;
		base::list < type_site > origins;

	};

	struct message_ref {

		int32_t packet = 0;
		int32_t stream = 0;
		int32_t order = 0;
		base::list < uint8_t > bytes;

	};

	struct protocol_report {

		bool framed = false;
		prefix framing = prefix::U32_LITTLE;
		int32_t messages = 0;
		field_guess length;
		field_guess opcode;
		field_guess sequence;
		base::list < message_type > types;

	};

	uint64_t load_field ( const uint8_t* data, int32_t size, const field_guess& field );

	void store_field ( uint8_t* data, const field_guess& field, uint64_t value );

	int32_t split_messages ( const capture& source, bool outgoing, protocol_report& out, base::list < message_ref >& messages );

	field_guess guess_length ( const base::list < message_ref >& messages );

	field_guess guess_sequence ( const base::list < message_ref >& messages, const field_guess& length );

	field_guess guess_opcode ( const base::list < message_ref >& messages, const field_guess& length, const field_guess& sequence );

	bool analyze_protocol ( const capture& source, bool outgoing, uint64_t main_base, uint64_t main_size, protocol_report& out );

	bool build_message ( const protocol_report& report, uint64_t opcode, const uint8_t* body, int32_t body_size, uint64_t sequence, base::list < uint8_t >& out );

	bool fields_overlap ( const field_guess& a, const field_guess& b );

}