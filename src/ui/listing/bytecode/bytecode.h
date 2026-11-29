#pragma once

#include "ui/listing/tokens/tokens.h"
#include "analysis/machine/machine.h"
#include "base/writer/writer.h"

namespace ui {

	bool wasm_extra ( const wasm::instruction& w );

	void bytecode_label ( const app& owner, uint64_t address, base::writer& out );

	int32_t bytecode_count ( const analysis::machine_ins& ins );

	int32_t bytecode_operand ( const analysis::machine_ins& ins, int32_t index, wchar_t* out, int32_t room, bool& label, bool& word, uint64_t& target );

	bool bytecode_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target );

}
