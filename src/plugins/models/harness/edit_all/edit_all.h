#pragma once

#include "plugins/api/api.h"
#include "assets/model_doc/model_doc.h"

namespace harness {

	int32_t first_of_kind ( const assets::kv3_tree& tree, assets::kv3_kind kind, const wchar_t* key );

	int32_t edit_model_doc ( assets::model_doc& doc );

	bool model_edit_all_mode ( plugin::host& owner );

}