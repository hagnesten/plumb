#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	struct retarget_map {

		base::list < int32_t > source;
		base::list < float > scale;
		int32_t mapped = 0;

	};

	bool same_bone_name ( const wchar_t* a, const wchar_t* b );

	void build_retarget_map ( const nm_skeleton& source, const nm_skeleton& target, retarget_map& out );

	bool retarget_part ( const nm_clip_data& source, const nm_clip_data& target_template, const nm_skeleton& target_skeleton, const retarget_map& map, nm_clip_data& out );

}