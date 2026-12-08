#pragma once

#include "plugins/models/core/core.h"

namespace models {

	struct model_check {

		base::text kind;
		base::text detail;

	};

	constexpr int32_t check_limit = 200;

	void run_model_checks ( const assets::editable_doc& doc, const assets::model_mesh& mesh, const base::list < assets::outline_item >& outline, const assets::asset_archive* archive, base::list < model_check >& out );

}