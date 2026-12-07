#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr int32_t anim_channel_position = 1;

	constexpr int32_t anim_channel_angle = 2;

	struct anim_channel {

		int32_t kind = 0;
		base::list < int32_t > bones;

	};

	struct anim_segment {

		int32_t channel = 0;
		base::list < uint8_t > container;

	};

	struct anim_block {

		int32_t start = 0;
		int32_t end = 0;
		base::list < int32_t > segments;

	};

	struct anim_clip {

		base::text name;
		float fps = 30.0f;
		int32_t frames = 1;
		bool looping = false;
		bool delta = false;
		base::list < anim_block > blocks;

	};

	struct anim_set {

		base::list < base::text > decoders;
		base::list < anim_channel > channels;
		base::list < anim_segment > segments;
		base::list < anim_clip > clips;

	};

	struct bone_pose {

		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	bool load_animations ( const uint8_t* data, uint64_t size, const model_mesh& model, anim_set& out );

	void read_packed_quaternion ( const uint8_t* bytes, float* out );

	float read_float_bits ( const uint8_t* bytes );

	void sample_clip ( const anim_set& set, const anim_clip& clip, int32_t frame, const model_mesh& model, base::list < bone_pose >& pose );

	void pose_matrices ( const model_mesh& model, const base::list < bone_pose >& pose, base::list < float >& world );

	void skin_vertices ( const model_mesh& model, const base::list < float >& world, base::list < float >& packed );

}