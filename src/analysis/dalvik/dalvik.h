#pragma once

#include "analysis/bytecode/bytecode.h"
#include "loader/dex/dex.h"

namespace analysis {

	x86::flow dalvik_flow ( dalvik::flow value );

	ref dalvik_field_access ( uint16_t opcode );

	bool dalvik_decode ( const database& db, uint64_t address, machine_ins& out );

	void dalvik_effect ( const database& db, const machine_ins& ins, machine_effect& fx );

	void dalvik_sweep ( database& db, const loader::binary& file, base::list < xref >& found );

	void dalvik_tries ( database& db, const loader::binary& file, const loader::dex_method& method, base::list < xref >& found );

}
