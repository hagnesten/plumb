#include "assets/nm_layout/nm_layout.h"
#include "base/math/math.h"

int32_t assets::nm_track_size ( const nm_track& track ) {

	return ( track.rotation_static ? 0 : 3 ) + ( track.translation_static ? 0 : 3 ) + ( track.scale_static ? 0 : 1 );

}

bool assets::build_nm_part ( nm_clip_data& part, const base::list < nm_transform >& poses, int32_t frames ) {

	int32_t count = part.tracks.count ( );

	if ( frames <= 0 || poses.count ( ) != frames * count )
		return false;

	for ( int32_t t = 0; t < count; t++ ) {

		nm_track& track = part.tracks [ static_cast < size_t > ( t ) ];
		const nm_transform& first = poses [ static_cast < size_t > ( t ) ];
		bool turning = false;
		float low [ 4 ] = { 1e30f, 1e30f, 1e30f, 1e30f };
		float high [ 4 ] = { -1e30f, -1e30f, -1e30f, -1e30f };

		for ( int32_t f = 0; f < frames; f++ ) {

			const nm_transform& value = poses [ static_cast < size_t > ( f * count + t ) ];
			float dot = math::abs ( value.rotation [ 0 ] * first.rotation [ 0 ] + value.rotation [ 1 ] * first.rotation [ 1 ] + value.rotation [ 2 ] * first.rotation [ 2 ] + value.rotation [ 3 ] * first.rotation [ 3 ] );

			turning = turning || 1.0f - dot > 1e-7f;

			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], value.translation [ k ] );
				high [ k ] = base::max ( high [ k ], value.translation [ k ] );

			}

			low [ 3 ] = base::min ( low [ 3 ], value.scale );
			high [ 3 ] = base::max ( high [ 3 ], value.scale );

		}

		track.rotation_static = !turning;

		for ( int32_t k = 0; k < 4; k++ )
			track.constant_rotation [ k ] = first.rotation [ k ];

		bool moving = high [ 0 ] - low [ 0 ] > 1e-6f || high [ 1 ] - low [ 1 ] > 1e-6f || high [ 2 ] - low [ 2 ] > 1e-6f;

		track.translation_static = !moving;

		for ( int32_t k = 0; k < 3; k++ ) {

			track.start [ k ] = moving ? low [ k ] : first.translation [ k ];
			track.length [ k ] = moving ? high [ k ] - low [ k ] : 0.0f;

		}

		bool scaling = high [ 3 ] - low [ 3 ] > 1e-6f;

		track.scale_static = !scaling;
		track.start [ 3 ] = scaling ? low [ 3 ] : first.scale;
		track.length [ 3 ] = scaling ? high [ 3 ] - low [ 3 ] : 0.0f;

	}

	int32_t running = 0;

	for ( nm_track& track : part.tracks ) {

		track.offset = running;
		running += nm_track_size ( track );

	}

	part.frames = frames;
	part.frame_offsets.clear ( );
	part.data.clear ( );

	for ( int32_t f = 0; f < frames; f++ )
		part.frame_offsets.push ( f * running );

	for ( int32_t i = 0; i < frames * running; i++ )
		part.data.push ( 0 );

	base::list < nm_transform > pose;

	for ( int32_t f = 0; f < frames; f++ ) {

		pose.clear ( );

		for ( int32_t t = 0; t < count; t++ )
			pose.push ( poses [ static_cast < size_t > ( f * count + t ) ] );

		if ( !encode_nm_part ( part, f, pose ) )
			return false;

	}

	return true;

}

bool assets::relayout_nm_part ( nm_clip_data& part, const base::list < bool >& rotation, const base::list < bool >& translation ) {

	int32_t count = part.tracks.count ( );

	if ( rotation.count ( ) != count || translation.count ( ) != count || part.frames <= 0 )
		return false;

	base::list < nm_transform > poses;
	base::list < nm_transform > pose;

	for ( int32_t f = 0; f < part.frames; f++ ) {

		if ( !sample_nm_part ( part, f, pose ) || pose.count ( ) != count )
			return false;

		for ( const nm_transform& value : pose )
			poses.push ( value );

	}

	for ( int32_t t = 0; t < count; t++ ) {

		nm_track& track = part.tracks [ static_cast < size_t > ( t ) ];

		if ( rotation [ static_cast < size_t > ( t ) ] )
			track.rotation_static = false;

		if ( translation [ static_cast < size_t > ( t ) ] && track.translation_static ) {

			track.translation_static = false;

			for ( int32_t k = 0; k < 3; k++ ) {

				float low = 1e30f;
				float high = -1e30f;

				for ( int32_t f = 0; f < part.frames; f++ ) {

					float value = poses [ static_cast < size_t > ( f * count + t ) ].translation [ k ];

					low = base::min ( low, value );
					high = base::max ( high, value );

				}

				track.start [ k ] = low;
				track.length [ k ] = high - low;

			}

		}

	}

	int32_t running = 0;

	for ( nm_track& track : part.tracks ) {

		track.offset = running;
		running += nm_track_size ( track );

	}

	part.frame_offsets.clear ( );

	for ( int32_t f = 0; f < part.frames; f++ )
		part.frame_offsets.push ( f * running );

	part.data.clear ( );

	for ( int32_t i = 0; i < part.frames * running; i++ )
		part.data.push ( 0 );

	for ( int32_t f = 0; f < part.frames; f++ ) {

		pose.clear ( );

		for ( int32_t t = 0; t < count; t++ )
			pose.push ( poses [ static_cast < size_t > ( f * count + t ) ] );

		if ( !encode_nm_part ( part, f, pose ) )
			return false;

	}

	return true;

}