#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	int32_t nm_track_size ( const nm_track& track );

	bool relayout_nm_part ( nm_clip_data& part, const base::list < bool >& rotation, const base::list < bool >& translation );

	bool build_nm_part ( nm_clip_data& part, const base::list < nm_transform >& poses, int32_t frames );

}