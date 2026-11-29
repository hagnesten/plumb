#pragma once

#include "analysis/bytecode/bytecode.h"
#include "loader/wasm/wasm.h"

namespace analysis {

	struct wasm_frame {

		uint64_t start = 0;
		int32_t opening = -1;
		uint32_t pending = 0;
		wasm::role kind = wasm::role::BLOCK;
		bool split = false;
		int32_t handlers = -1;
		uint32_t filled = 0;

	};

	struct wasm_pending {

		uint32_t level = 0;
		uint32_t link = 0;
		int32_t item = -1;

	};

	struct wasm_wait {

		uint32_t level = 0;
		uint32_t slot = 0;
		uint64_t site = 0;

	};

	uint32_t wasm_catch_count ( const uint8_t* data, uint64_t at, uint64_t end );

	bool wasm_handlers ( const database& db, uint64_t site, base::list < uint64_t >& out );

	bool wasm_remark ( const database& db, uint64_t address, const machine_ins& ins, base::writer& out );

	x86::flow wasm_flow ( wasm::flow value );

	bool wasm_decode ( const database& db, uint64_t address, machine_ins& out );

	void wasm_effect ( const database& db, const machine_ins& ins, machine_effect& fx );

	bool wasm_string ( const database& db, uint64_t value, uint64_t& address );

	void wasm_sweep ( database& db, const loader::binary& file, base::list < xref >& found );

}
