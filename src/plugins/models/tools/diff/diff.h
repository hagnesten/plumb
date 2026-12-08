#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t diff_line_limit = 400;

	int32_t diff_docs ( const assets::editable_doc& before, const assets::editable_doc& after, base::list < base::text >& out, int32_t limit );

}