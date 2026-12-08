#include "assets/keys/keys.h"
#include "assets/nm_layout/nm_layout.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"

void assets::slerp ( const float* a, const float* b, float t, float* out ) {

	float dot = a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ];
	float sign = dot < 0.0f ? -1.0f : 1.0f;
	float made [ 4 ];

	dot *= sign;

	if ( dot > 0.9995f ) {

		for ( int32_t k = 0; k < 4; k++ )
			made [ k ] = a [ k ] + ( b [ k ] * sign - a [ k ] ) * t;

	} else {

		float angle = math::acos ( dot );
		float s = math::sin ( angle );
		float wa = math::sin ( ( 1.0f - t ) * angle ) / s;
		float wb = math::sin ( t * angle ) / s * sign;

		for ( int32_t k = 0; k < 4; k++ )
			made [ k ] = a [ k ] * wa + b [ k ] * wb;

	}

	float length = math::sqrt ( made [ 0 ] * made [ 0 ] + made [ 1 ] * made [ 1 ] + made [ 2 ] * made [ 2 ] + made [ 3 ] * made [ 3 ] );

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = length > 0.0f ? made [ k ] / length : ( k == 3 ? 1.0f : 0.0f );

}

void assets::key_translation ( const key_track& track, int32_t frame, float* out ) {

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = 0.0f;

	if ( track.keys.empty ( ) )
		return;

	const bone_key& first = track.keys [ 0 ];
	const bone_key& last = track.keys [ static_cast < size_t > ( track.keys.count ( ) - 1 ) ];
	const bone_key* a = &first;
	const bone_key* b = &first;

	if ( frame >= last.frame ) {

		a = &last;
		b = &last;

	} else if ( frame > first.frame ) {

		for ( int32_t i = 0; i + 1 < track.keys.count ( ); i++ )
			if ( frame >= track.keys [ static_cast < size_t > ( i ) ].frame && frame <= track.keys [ static_cast < size_t > ( i + 1 ) ].frame ) {

				a = &track.keys [ static_cast < size_t > ( i ) ];
				b = &track.keys [ static_cast < size_t > ( i + 1 ) ];

				break;

			}

	}

	float t = b->frame > a->frame ? static_cast < float > ( frame - a->frame ) / static_cast < float > ( b->frame - a->frame ) : 0.0f;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = a->translation [ k ] + ( b->translation [ k ] - a->translation [ k ] ) * t;

}

bool assets::keys_move ( const key_track& track ) {

	for ( const bone_key& key : track.keys )
		if ( key.translation [ 0 ] != 0.0f || key.translation [ 1 ] != 0.0f || key.translation [ 2 ] != 0.0f )
			return true;

	return false;

}

void assets::set_key ( base::list < key_track >& tracks, int32_t track, int32_t frame, const float* rotation, const float* translation ) {

	key_track* target = nullptr;

	for ( key_track& item : tracks )
		if ( item.track == track )
			target = &item;

	if ( !target ) {

		target = &tracks.emplace ( );
		target->track = track;

	}

	for ( bone_key& key : target->keys )
		if ( key.frame == frame ) {

			for ( int32_t k = 0; k < 4; k++ )
				key.rotation [ k ] = rotation [ k ];

			for ( int32_t k = 0; k < 3; k++ )
				key.translation [ k ] = translation ? translation [ k ] : 0.0f;

			return;

		}

	int32_t at = target->keys.count ( );

	target->keys.emplace ( );

	while ( at > 0 && target->keys [ static_cast < size_t > ( at - 1 ) ].frame > frame ) {

		target->keys [ static_cast < size_t > ( at ) ] = target->keys [ static_cast < size_t > ( at - 1 ) ];
		at--;

	}

	bone_key& made = target->keys [ static_cast < size_t > ( at ) ];

	made.frame = frame;

	for ( int32_t k = 0; k < 4; k++ )
		made.rotation [ k ] = rotation [ k ];

	for ( int32_t k = 0; k < 3; k++ )
		made.translation [ k ] = translation ? translation [ k ] : 0.0f;

}

bool assets::remove_key ( base::list < key_track >& tracks, int32_t track, int32_t frame ) {

	for ( int32_t t = 0; t < tracks.count ( ); t++ ) {

		key_track& item = tracks [ static_cast < size_t > ( t ) ];

		if ( item.track != track )
			continue;

		for ( int32_t k = 0; k < item.keys.count ( ); k++ ) {

			if ( item.keys [ static_cast < size_t > ( k ) ].frame != frame && frame >= 0 )
				continue;

			for ( int32_t m = k; m + 1 < item.keys.count ( ); m++ )
				item.keys [ static_cast < size_t > ( m ) ] = item.keys [ static_cast < size_t > ( m + 1 ) ];

			item.keys.resize ( item.keys.count ( ) - 1 );
			k--;

		}

		if ( item.keys.empty ( ) ) {

			for ( int32_t m = t; m + 1 < tracks.count ( ); m++ )
				tracks [ static_cast < size_t > ( m ) ] = tracks [ static_cast < size_t > ( m + 1 ) ];

			tracks.resize ( tracks.count ( ) - 1 );

		}

		return true;

	}

	return false;

}

void assets::key_rotation ( const key_track& track, int32_t frame, float* out ) {

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = 0.0f;
	out [ 3 ] = 1.0f;

	if ( track.keys.empty ( ) )
		return;

	const bone_key& first = track.keys [ 0 ];
	const bone_key& last = track.keys [ static_cast < size_t > ( track.keys.count ( ) - 1 ) ];

	if ( frame <= first.frame ) {

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] = first.rotation [ k ];

		return;

	}

	if ( frame >= last.frame ) {

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] = last.rotation [ k ];

		return;

	}

	for ( int32_t i = 0; i + 1 < track.keys.count ( ); i++ ) {

		const bone_key& a = track.keys [ static_cast < size_t > ( i ) ];
		const bone_key& b = track.keys [ static_cast < size_t > ( i + 1 ) ];

		if ( frame >= a.frame && frame <= b.frame ) {

			slerp ( a.rotation, b.rotation, static_cast < float > ( frame - a.frame ) / static_cast < float > ( base::max ( 1, b.frame - a.frame ) ), out );

			return;

		}

	}

}

bool assets::track_keyable ( const nm_clip_data& part, int32_t track ) {

	return track >= 0 && track < part.tracks.count ( );

}

bool assets::bake_keys ( const nm_clip_data& base_part, const base::list < key_track >& tracks, nm_clip_data& out ) {

	out = base_part;

	base::list < bool > animate_rotation;
	base::list < bool > animate_translation;
	bool relayout = false;

	for ( int32_t t = 0; t < out.tracks.count ( ); t++ ) {

		animate_rotation.push ( false );
		animate_translation.push ( false );

	}

	for ( const key_track& item : tracks ) {

		if ( !track_keyable ( out, item.track ) )
			return false;

		const nm_track& track = out.tracks [ static_cast < size_t > ( item.track ) ];

		if ( track.rotation_static ) {

			animate_rotation [ static_cast < size_t > ( item.track ) ] = true;
			relayout = true;

		}

		if ( track.translation_static && keys_move ( item ) ) {

			animate_translation [ static_cast < size_t > ( item.track ) ] = true;
			relayout = true;

		}

	}

	if ( relayout && !relayout_nm_part ( out, animate_rotation, animate_translation ) )
		return false;

	base::list < nm_transform > poses;
	base::list < nm_transform > pose;
	int32_t track_count = base_part.tracks.count ( );

	for ( int32_t f = 0; f < out.frames; f++ ) {

		if ( !sample_nm_part ( base_part, f, pose ) || pose.count ( ) != track_count )
			return false;

		for ( const key_track& item : tracks ) {

			nm_transform& value = pose [ static_cast < size_t > ( item.track ) ];
			float turn [ 4 ];

			key_rotation ( item, f, turn );
			quaternion_multiply ( value.rotation, turn, value.rotation );

			if ( keys_move ( item ) ) {

				float shift [ 3 ];

				key_translation ( item, f, shift );

				for ( int32_t k = 0; k < 3; k++ )
					value.translation [ k ] += shift [ k ];

			}

		}

		for ( const nm_transform& value : pose )
			poses.push ( value );

	}

	for ( const key_track& item : tracks ) {

		if ( !keys_move ( item ) )
			continue;

		nm_track& track = out.tracks [ static_cast < size_t > ( item.track ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			float low = 1e30f;
			float high = -1e30f;

			for ( int32_t f = 0; f < out.frames; f++ ) {

				float value = poses [ static_cast < size_t > ( f * track_count + item.track ) ].translation [ k ];

				low = base::min ( low, value );
				high = base::max ( high, value );

			}

			track.start [ k ] = low;
			track.length [ k ] = high - low;

		}

	}

	for ( int32_t f = 0; f < out.frames; f++ ) {

		pose.clear ( );

		for ( int32_t t = 0; t < track_count; t++ )
			pose.push ( poses [ static_cast < size_t > ( f * track_count + t ) ] );

		if ( !encode_nm_part ( out, f, pose ) )
			return false;

	}

	return true;

}