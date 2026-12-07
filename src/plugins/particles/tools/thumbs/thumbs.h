#pragma once

#include "assets/particle_sim/particle_sim.h"

namespace particles {

	constexpr int32_t thumb_limit = 24;

	constexpr float thumb_loop = 3.0f;

	constexpr float thumb_rest = 0.4f;

	constexpr int32_t thumb_children = 12;

	constexpr int32_t thumb_steps = 6;

	constexpr float thumb_shrink = 0.02f;

	constexpr float thumb_angle = 0.6f;

	struct import_thumb {

		int32_t entry = -1;
		assets::particle_scene scene;
		double used = 0.0;
		double clock = 0.0;
		float carry = 0.0f;
		bool ok = false;
		float center [ 3 ] = { };
		float reach = 0.0f;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		bool spanned = false;

	};

	void thumb_step ( import_thumb& thumb, double now );

	void thumb_project ( const import_thumb& thumb, const float* position, float& u, float& v );

}