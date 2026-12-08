#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	enum class blend_mode : int32_t {

		OVERRIDE,
		ADDITIVE,

	};

	bool subtree_mask ( const nm_skeleton& skeleton, const wchar_t* root, base::list < float >& out );

	int32_t blend_source_frame ( int32_t frame, int32_t frames, int32_t other_frames );

	bool blend_parts ( const nm_clip_data& a, const nm_clip_data& b, float weight, const base::list < float >& mask, blend_mode mode, nm_clip_data& out );

}