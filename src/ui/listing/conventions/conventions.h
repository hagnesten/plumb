#pragma once

#include "loader/binary/binary.h"
#include "analysis/database/database.h"
#include "base/writer/writer.h"

namespace ui {

	int32_t described_arguments ( const loader::binary& file, uint64_t start, uint64_t end, const char* const** names );

	void described_summary ( const loader::binary& file, const analysis::function_info& info, base::writer& out );

}