#pragma once

#include "ui/listing/tokens/tokens.h"
#include "analysis/machine/machine.h"
#include "base/writer/writer.h"

namespace ui {

	bool machine_punctuation ( wchar_t value );

	bool machine_modifier ( const wchar_t* text, int32_t length );

	void machine_tokens ( const wchar_t* text, int32_t length, bool word, token_line& line );

	int32_t machine_count ( const analysis::machine_ins& ins );

	int32_t machine_operand ( const analysis::machine_ins& ins, int32_t index, wchar_t* out, int32_t room, bool& label, bool& word, uint64_t& target );

	bool put_inline_target ( const analysis::machine_ins& ins, wchar_t* text, int32_t size, bool word, token_line& line, const app* owner );

	void format_machine ( const analysis::machine_ins& ins, token_line& line, const app* owner );

	tone machine_tone ( const analysis::machine_ins& ins );

	bool machine_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target );

}