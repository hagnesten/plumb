#pragma once

#include "assets/editable_doc/editable_doc.h"

namespace assets {

	float blob_float ( const base::list < uint8_t >& blob, int32_t at );

	void set_blob_float ( base::list < uint8_t >& blob, int32_t at, float value );

	bool physics_part_center ( const kv3_tree& tree, int32_t part, float* center );

	bool transform_physics_part ( kv3_tree& tree, int32_t part, const float* offset, float scale );

	float hull_plane_slack ( const kv3_tree& tree, int32_t hull );

	int32_t physics_part_node ( const kv3_tree& tree, int32_t index );

}