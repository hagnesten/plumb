#pragma once

#include "analysis/bytecode/bytecode.h"
#include "loader/dex/dex.h"

namespace analysis {

	struct dalvik_shape {

		uint32_t first_line = 0;
		uint32_t line_count = 0;
		uint32_t first_local = 0;
		uint32_t local_count = 0;
		uint32_t first_event = 0;
		uint32_t event_count = 0;

	};

	struct dalvik_chunk {

		int32_t first = 0;
		int32_t count = 0;
		uint64_t decoded = 0;
		base::list < xref > refs;
		base::list < bytecode_payload > payloads;
		base::list < bytecode_try > tries;
		base::list < bytecode_catch > catches;
		base::list < bytecode_link > links;
		base::list < uint64_t > cases;
		base::list < bytecode_line > lines;
		base::list < bytecode_local > locals;
		base::list < bytecode_event > events;
		base::list < dalvik_shape > shapes;

	};

	struct dalvik_job {

		database* db = nullptr;
		const loader::binary* file = nullptr;
		const base::list < int32_t >* picked = nullptr;
		base::list < dalvik_chunk >* chunks = nullptr;
		long next = 0;

	};

	x86::flow dalvik_flow ( dalvik::flow value );

	ref dalvik_field_access ( uint16_t opcode );

	bool dalvik_decode ( const database& db, uint64_t address, machine_ins& out );

	void dalvik_effect ( const database& db, const machine_ins& ins, machine_effect& fx );

	void dalvik_mark ( database& db, uint64_t address, uint64_t length );

	void dalvik_label ( database& db, uint64_t address );

	void dalvik_tries ( database& db, const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out );

	void dalvik_debug ( const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out );

	void dalvik_method ( database& db, const loader::binary& file, const loader::dex_method& method, dalvik_chunk& out );

	uint32_t dalvik_worker ( void* parameter );

	void dalvik_merge ( bytecode_state& state, dalvik_chunk& chunk, base::list < xref >& found );

	void dalvik_sweep ( database& db, const loader::binary& file, base::list < xref >& found );

}
