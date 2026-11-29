#pragma once

#include "analysis/database/database.h"
#include "analysis/machine/machine.h"

namespace analysis {

	struct bytecode_link {

		uint64_t address = 0;
		uint64_t target = 0;
		uint32_t first = 0;
		uint32_t count = 0;
		x86::flow control = x86::flow::NONE;
		bool direct = false;
		bool conditional = false;

	};

	struct bytecode_payload {

		uint64_t address = 0;
		uint64_t end = 0;
		uint64_t owner = 0;
		uint32_t width = 0;
		uint32_t count = 0;
		uint16_t ident = 0;

	};

	struct bytecode_catch {

		uint64_t handler = 0;
		uint32_t type = 0xFFFFFFFFu;

	};

	struct bytecode_try {

		uint64_t start = 0;
		uint64_t end = 0;
		uint32_t first = 0;
		uint32_t count = 0;

	};

	struct bytecode_line {

		uint64_t address = 0;
		uint32_t line = 0;

	};

	struct bytecode_local {

		uint64_t start = 0;
		uint64_t end = 0;
		uint32_t reg = 0;
		uint32_t name = 0xFFFFFFFFu;
		uint32_t type = 0xFFFFFFFFu;
		uint32_t signature = 0xFFFFFFFFu;
		uint8_t kind = 0;

	};

	struct bytecode_event {

		uint64_t address = 0;
		uint32_t reg = 0;
		uint32_t value = 0xFFFFFFFFu;
		uint32_t type = 0xFFFFFFFFu;
		uint32_t signature = 0xFFFFFFFFu;
		uint8_t kind = 0;

	};

	struct bytecode_method {

		uint64_t start = 0;
		uint64_t code = 0;
		uint64_t end = 0;
		uint64_t tail = 0;
		uint32_t first_line = 0;
		uint32_t line_count = 0;
		uint32_t first_local = 0;
		uint32_t local_count = 0;
		uint32_t first_event = 0;
		uint32_t event_count = 0;
		uint16_t registers = 0;
		uint16_t ins = 0;
		uint16_t outs = 0;
		uint16_t tries = 0;

	};

	struct bytecode_state {

		base::list < bytecode_link > links;
		base::list < uint64_t > cases;
		base::list < bytecode_payload > payloads;
		base::list < bytecode_try > tries;
		base::list < bytecode_catch > catches;
		base::list < bytecode_method > methods;
		base::list < bytecode_line > lines;
		base::list < bytecode_local > locals;
		base::list < bytecode_event > events;

	};

	bool bytecode_build ( database& db, const loader::binary& file, double started );

	void bytecode_release ( database& db );

	void bytecode_mark ( database& db, uint64_t address, uint64_t length );

	void bytecode_label ( database& db, uint64_t address );

	void bytecode_ref ( base::list < xref >& out, uint64_t target, uint64_t source, ref type );

	const bytecode_link* bytecode_link_at ( const database& db, uint64_t address );

	const bytecode_payload* bytecode_payload_at ( const database& db, uint64_t address );

	const bytecode_try* bytecode_try_at ( const database& db, uint64_t address );

	const bytecode_method* bytecode_method_at ( const database& db, uint64_t address );

	const bytecode_method* bytecode_method_of ( const database& db, uint64_t address );

	int32_t bytecode_line_at ( const database& db, uint64_t address, bool& starts );

	const bytecode_local* bytecode_local_at ( const database& db, uint32_t reg, uint64_t address );

	void bytecode_handlers ( const database& db, uint64_t from, uint64_t to, base::list < uint64_t >& out );

	int32_t bytecode_events_at ( const database& db, uint64_t address, const bytecode_event*& first );

	void bytecode_event_addresses ( const database& db, uint64_t from, uint64_t to, base::list < uint64_t >& out );

	bool bytecode_decode ( const database& db, uint64_t address, machine_ins& out );

	bool bytecode_effect ( const database& db, uint64_t address, machine_ins& ins, machine_effect& fx );

	bool bytecode_targets ( const database& db, uint64_t site, base::list < uint64_t >& out );

	void bytecode_entries ( const database& db, uint64_t function, base::list < uint64_t >& out );

	bool bytecode_bounds ( const database& db, uint64_t address, const uint8_t*& bytes, uint64_t& room );

}
