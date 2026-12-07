#pragma once

#include "assets/editable_doc/editable_doc.h"

namespace assets {

	constexpr float nm_quaternion_low = -0.70710678f;

	constexpr float nm_quaternion_range = 1.41421356f;

	constexpr int32_t nm_secondary_depth = 4;

	struct nm_transform {

		float translation [ 3 ] = { };
		float scale = 1.0f;
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	struct nm_track {

		float start [ 4 ] = { };
		float length [ 4 ] = { };
		float constant_rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		bool rotation_static = true;
		bool translation_static = true;
		bool scale_static = true;
		int32_t offset = 0;

	};

	struct nm_clip_data {

		base::text skeleton;
		int32_t frames = 0;
		float duration = 0.0f;
		bool additive = false;
		int32_t parent = -1;
		int32_t node = -1;
		base::list < uint16_t > data;
		base::list < int32_t > frame_offsets;
		base::list < nm_track > tracks;
		base::list < float > root_motion;
		base::list < base::text > events;

	};

	struct nm_clip {

		base::list < nm_clip_data > parts;

	};

	struct nm_skeleton {

		base::text id;
		base::list < base::text > bones;
		base::list < int32_t > parents;
		base::list < nm_transform > reference;
		base::list < base::text > secondary_skeletons;
		base::list < base::text > secondary_bones;

	};

	struct nm_sample_check {

		int64_t rotations = 0;
		int64_t bad_rotations = 0;
		int64_t reads = 0;
		int64_t bad_reads = 0;
		double rotation_step = 0.0;
		int64_t rotation_steps = 0;

	};

	bool load_nm_part ( const kv3_tree& tree, int32_t node, int32_t parent, int32_t depth, nm_clip& out );

	bool load_nm_clip ( const uint8_t* data, uint64_t size, nm_clip& out );

	bool load_nm_skeleton ( const uint8_t* data, uint64_t size, nm_skeleton& out );

	bool decode_nm_quaternion ( uint16_t a, uint16_t b, uint16_t c, float* out );

	bool sample_nm_part ( const nm_clip_data& part, int32_t frame, base::list < nm_transform >& out, nm_sample_check* check = nullptr );

	bool read_nm_transform ( const kv3_tree& tree, int32_t node, nm_transform& out );

	void encode_nm_quaternion ( const float* rotation, uint16_t* out );

	uint16_t quantize_nm ( float value, float start, float length );

	bool encode_nm_part ( nm_clip_data& part, int32_t frame, const base::list < nm_transform >& pose );

	void store_nm_part ( kv3_tree& tree, const nm_clip_data& part );

}