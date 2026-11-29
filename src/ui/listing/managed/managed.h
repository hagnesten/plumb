#pragma once

#include "ui/listing/tokens/tokens.h"
#include "analysis/managed/managed.h"
#include "base/writer/writer.h"

namespace ui {

	void format_managed ( const analysis::managed_ins& ins, token_line& line, const app* owner );

	tone managed_tone ( const analysis::managed_ins& ins );

	bool managed_note ( const app& owner, const analysis::managed_ins& ins, base::writer& out, tone& color, uint64_t& target );

	void managed_summary ( const app& owner, uint64_t function, base::writer& out );

}
