#pragma once

#include "assets/nm_anim/nm_anim.h"

namespace assets {

	struct bone_key {

		int32_t frame = 0;
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float translation [ 3 ] = { };

	};

	struct key_track {

		int32_t track = -1;
		base::list < bone_key > keys;

	};

	void slerp ( const float* a, const float* b, float t, float* out );

	void set_key ( base::list < key_track >& tracks, int32_t track, int32_t frame, const float* rotation, const float* translation = nullptr );

	void key_translation ( const key_track& track, int32_t frame, float* out );

	bool keys_move ( const key_track& track );

	bool remove_key ( base::list < key_track >& tracks, int32_t track, int32_t frame );

	void key_rotation ( const key_track& track, int32_t frame, float* out );

	bool track_keyable ( const nm_clip_data& part, int32_t track );

	bool bake_keys ( const nm_clip_data& base_part, const base::list < key_track >& tracks, nm_clip_data& out );

}