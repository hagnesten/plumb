#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr float ragdoll_step = 1.0f / 60.0f;

	constexpr int32_t ragdoll_iterations = 12;

	struct ragdoll_link {

		int32_t parent = -1;
		int32_t child = -1;
		float rest = 0.0f;
		float swing = 0.0f;
		float bend = 0.0f;
		int32_t above = -1;

	};

	struct ragdoll_state {

		base::list < int32_t > bones;
		base::list < float > current;
		base::list < float > previous;
		base::list < ragdoll_link > links;
		float ground = 0.0f;
		float gravity = 386.0f;
		int32_t steps = 0;

	};

	int32_t ragdoll_particle ( const ragdoll_state& state, int32_t bone );

	bool setup_ragdoll ( const model_mesh& mesh, const base::list < float >& world, const int32_t* pairs, int32_t pair_count, const float* swings, ragdoll_state& out );

	float segment_angle ( const float* a, const float* b, const float* c );

	void step_ragdoll ( ragdoll_state& state );

	void pose_ragdoll ( const model_mesh& mesh, const base::list < float >& start, const ragdoll_state& state, base::list < float >& out );

	float ragdoll_stretch ( const ragdoll_state& state );

}