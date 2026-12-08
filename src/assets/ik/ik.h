#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	void rotate_vector ( const float* axis, float angle, const float* in, float* out );

	bool arc_between ( const float* from, const float* to, float* axis, float& angle );

	void rotate_subtree ( const model_mesh& mesh, base::list < float >& world, int32_t bone, const float* pivot, const float* axis, float angle );

	bool solve_two_bone ( const model_mesh& mesh, base::list < float >& world, int32_t end, const float* target, float* reached );

	bool solve_look_at ( const model_mesh& mesh, base::list < float >& world, int32_t bone, const float* target, const float* local_axis );

	constexpr int32_t aim_chain_limit = 16;

	constexpr int32_t aim_passes = 24;

	float aim_error ( const base::list < float >& world, int32_t end, const float* local_origin, const float* local_axis, const float* target );

	bool solve_aim ( const model_mesh& mesh, base::list < float >& world, int32_t end, int32_t chain, const float* local_origin, const float* local_axis, const float* target, float* error );

}