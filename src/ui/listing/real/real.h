#pragma once

#include "ui/core/app/app.h"
#include "x86/instruction/instruction.h"

namespace ui {

	bool real_listing ( const app& owner );

	bool real_linear ( const app& owner, const x86::instruction& ins, const x86::operand& item, uint64_t& out );

	bool real_offset_name ( const app& owner, uint64_t at, uint64_t raw, uint8_t size, wchar_t* out, int32_t room );

	bool real_resolved_note ( const app& owner, const x86::instruction& ins, base::writer& note, uint64_t& target );

	void real_banner_range ( const loader::binary& file, uint64_t start, uint64_t span, base::writer& out );

}
