#pragma once

#include "assets/nm_anim/nm_anim.h"
#include "assets/smd_io/smd_io.h"

namespace assets {

	bool clip_to_smd_frames ( const nm_clip_data& part, base::list < float >& out );

	int32_t smd_to_clip ( const smd_scene& scene, const nm_skeleton& skeleton, const nm_clip_data& template_part, nm_clip_data& out );

}