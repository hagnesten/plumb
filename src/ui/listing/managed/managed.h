#pragma once

#include "ui/listing/tokens/tokens.h"
#include "analysis/managed/managed.h"
#include "base/writer/writer.h"

namespace ui {

	void managed_put_text ( token_line& line, const wchar_t* text, x86::token type, uint64_t target );

	void managed_put_label ( token_line& line, const app* owner, uint64_t target );

	void managed_cil_operand ( const analysis::managed_ins& ins, token_line& line, const app* owner );

	void managed_jvm_operand ( const analysis::managed_ins& ins, token_line& line, const app* owner );

	void managed_label_text ( base::writer& out, uint64_t offset, bool cil );

	void format_managed ( const analysis::managed_ins& ins, token_line& line, const app* owner );

	tone managed_tone ( const analysis::managed_ins& ins );

	bool managed_note ( const app& owner, const analysis::managed_ins& ins, base::writer& out, tone& color, uint64_t& target );

	void managed_summary ( const app& owner, uint64_t function, base::writer& out );

}
