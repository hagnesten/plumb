#include "assets/nm_layout/nm_layout.h"
#include "base/math/math.h"

int32_t assets::nm_track_size ( const nm_track& track ) {

	return ( track.rotation_static ? 0 : 3 ) + ( track.translation_static ? 0 : 3 ) + ( track.scale_static ? 0 : 1 );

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