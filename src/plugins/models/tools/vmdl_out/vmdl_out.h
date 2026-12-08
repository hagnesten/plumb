#pragma once

#include "plugins/models/core/core.h"

namespace models {

	struct vmdl_counts {

		int32_t attachments = 0;
		int32_t hitboxes = 0;
		int32_t hitbox_sets = 0;
		int32_t body_groups = 0;
		int32_t animations = 0;
		int32_t meshes = 0;

	};

	int32_t vmdl_node ( assets::kv3_tree& tree, int32_t parent, const wchar_t* class_name );

	int32_t vmdl_children ( assets::kv3_tree& tree, int32_t node );

	void vmdl_string ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, const wchar_t* value );

	void vmdl_number ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, double value );

	void vmdl_vector ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, const double* values, int32_t count );

	bool node_vector ( const assets::kv3_tree& tree, int32_t node, const wchar_t* key, double* out, int32_t count );

	void build_vmdl ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, const wchar_t* mesh_file, assets::kv3_tree& out, vmdl_counts& counts );

	void count_vmdl ( const assets::kv3_tree& tree, int32_t node, vmdl_counts& counts );

}