#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t editor_children_section = 5;

	constexpr float editor_drag_start_distance = 4.0f;

	int32_t section_of_class ( const assets::particle_schema& schema, const wchar_t* name );

	int32_t section_of_list ( const assets::kv3_tree& tree, int32_t list );

	void editor_scale_vector ( assets::kv3_tree& tree, int32_t vector, int32_t part, double before, double after );

}