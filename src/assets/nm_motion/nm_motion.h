#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	struct nm_root_motion {

		base::list < nm_transform > transforms;
		float linear = 0.0f;
		float angular = 0.0f;
		nm_transform delta;

	};

	struct nm_event {

		int32_t node = -1;
		base::text kind;
		base::text label;
		float start = 0.0f;
		float duration = 0.0f;

	};

	bool read_root_motion ( const kv3_tree& tree, int32_t part, nm_root_motion& out );

	void root_motion_derived ( const base::list < nm_transform >& transforms, float duration, float& linear, float& angular, nm_transform& delta );

	bool write_root_motion ( kv3_tree& tree, int32_t part, const base::list < nm_transform >& transforms );

	bool read_nm_events ( const kv3_tree& tree, int32_t part, base::list < nm_event >& out );

	bool set_nm_event_time ( kv3_tree& tree, int32_t part, int32_t index, float start, float duration );

	int32_t add_nm_event ( kv3_tree& tree, int32_t part, const wchar_t* id, float start, float duration );

	bool remove_nm_event ( kv3_tree& tree, int32_t part, int32_t index );

}