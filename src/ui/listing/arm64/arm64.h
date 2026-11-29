#pragma once

#include "ui/listing/tokens/tokens.h"
#include "arm64/instruction/instruction.h"
#include "base/writer/writer.h"

namespace ui {

	bool arm_punctuation ( wchar_t value );

	void format_arm ( const arm64::instruction& ins, token_line& line, const app* owner );

	tone arm_tone ( const arm64::instruction& ins );

	x86::flow arm_flow ( arm64::flow value );

	void arm_string ( const app& owner, int32_t index, base::writer& out );

	bool arm_note ( const app& owner, uint64_t address, const arm64::instruction& ins, base::writer& out, tone& color, uint64_t& target );

}
