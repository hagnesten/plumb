#pragma once

#include "assets/editable_doc/editable_doc.h"

namespace assets {

	struct joint_info {

		int32_t node = -1;
		int32_t type = 0;
		int32_t body1 = -1;
		int32_t body2 = -1;
		float frame1 [ 8 ] = { };
		float frame2 [ 8 ] = { };
		bool swing = false;
		bool twist = false;
		float swing_max = 0.0f;
		float twist_min = 0.0f;
		float twist_max = 0.0f;

	};

	int32_t joint_list ( const kv3_tree& phys );

	bool read_joints ( const kv3_tree& phys, base::list < joint_info >& out );

	const wchar_t* body_bone_name ( const kv3_tree& phys, int32_t body );

	bool frame_matrix ( const float* frame, float* out );

	bool joint_anchor ( const editable_doc& doc, const kv3_tree& phys, const joint_info& joint, int32_t side, float* out );

	bool set_joint_limits ( kv3_tree& phys, int32_t index, float swing_max, float twist_min, float twist_max );

	bool add_joint ( const editable_doc& doc, kv3_tree& phys, int32_t body1, int32_t body2 );

	bool remove_joint ( kv3_tree& phys, int32_t index );

}