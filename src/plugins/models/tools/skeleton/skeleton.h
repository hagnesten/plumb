#pragma once

#include "plugins/models/core/core.h"
#include "assets/skeleton_edit/skeleton_edit.h"

namespace models {

	enum class skeleton_op : int32_t {

		RENAME,
		ADD,
		REPARENT,
		REMOVE,
		BIND_POSE,
		ATTACH,

	};

	bool apply_skeleton_op ( assets::editable_doc& doc, skeleton_op op, const wchar_t* first, const wchar_t* second, const float* values, int32_t count, base::writer& note );

	bool snapshot_step ( const assets::editable_doc& before, const assets::editable_doc& after, const base::list < bool >& touched, doc_history::doc_step& out );

}