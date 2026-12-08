#pragma once

#include "assets/dmx/dmx.h"
#include "assets/key_motion/key_motion.h"

namespace assets {

	void motion_to_dmx ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < nm_transform >& poses, int32_t frames, float step, const wchar_t* name, dmx_document& out );

	bool read_dmx_motion ( const dmx_document& doc, int32_t animation, float step, key_motion& out, base::text& problem );

}