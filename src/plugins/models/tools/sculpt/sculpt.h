#pragma once

#include "plugins/models/core/core.h"
#include "assets/sculpt/sculpt.h"

namespace models {

	struct sculpt_totals {

		int32_t dabs = 0;
		int32_t vertices = 0;
		int64_t normals = 0;
		float largest_move = 0.0f;

	};

	bool parse_sculpt_points ( const wchar_t* text, base::list < float >& out );

	bool sculpt_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const base::list < float >& points, const assets::sculpt_settings& settings, doc_history::doc_step* step, sculpt_totals& out, base::text& problem );

}