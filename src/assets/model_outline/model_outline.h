#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	enum class outline_kind : int32_t {

		GROUP,
		MESH,
		MATERIAL,
		BODY_GROUP,
		LOD,
		BONE,
		ATTACHMENT,
		HITBOX_SET,
		HITBOX,
		PHYSICS,
		ANIMATION,
		SEQUENCE,

	};

	struct outline_item {

		outline_kind kind = outline_kind::GROUP;
		base::text name;
		int32_t parent = -1;
		int32_t depth = 0;
		int32_t block = -1;
		int32_t node = -1;
		int32_t count = 0;
		int64_t stat = -1;

	};

	int32_t outline_add ( base::list < outline_item >& out, outline_kind kind, const wchar_t* name, int32_t parent, int32_t block, int32_t node );

	void outline_bones ( const kv3_tree& tree, int32_t skeleton, int32_t block, int32_t group, base::list < outline_item >& out );

	void build_model_outline ( const editable_doc& doc, const model_mesh& mesh, base::list < outline_item >& out );

}