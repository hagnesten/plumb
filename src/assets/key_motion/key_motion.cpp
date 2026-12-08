#include "assets/key_motion/key_motion.h"
#include "assets/keys/keys.h"
#include "base/math/math.h"

void assets::sample_key_channel ( const key_channel& channel, float time, float* out ) {

	int32_t keys = channel.times.count ( );
	int32_t width = channel.width;
	int32_t stride = channel.mode == key_mode_cubic ? 3 : 1;
	int32_t middle = channel.mode == key_mode_cubic ? 1 : 0;

	if ( keys <= 0 || width <= 0 || channel.values.count ( ) < keys * stride * width )
		return;

	auto value = [ & ] ( int32_t key, int32_t part ) {

		return channel.values.data ( ) + static_cast < size_t > ( ( key * stride + part ) * width );

	};

	auto copy = [ & ] ( const float* from ) {

		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = from [ k ];

	};

	if ( keys == 1 || time <= channel.times [ 0 ] ) {

		copy ( value ( 0, middle ) );

		return;

	}

	if ( time >= channel.times [ static_cast < size_t > ( keys - 1 ) ] ) {

		copy ( value ( keys - 1, middle ) );

		return;

	}

	int32_t low = 0;
	int32_t high = keys - 1;

	while ( high - low > 1 ) {

		int32_t mid = ( low + high ) / 2;

		if ( channel.times [ static_cast < size_t > ( mid ) ] <= time )
			low = mid;
		else
			high = mid;

	}

	float t0 = channel.times [ static_cast < size_t > ( low ) ];
	float span = channel.times [ static_cast < size_t > ( high ) ] - t0;
	float u = span > 0.0f ? ( time - t0 ) / span : 0.0f;

	if ( time - t0 <= key_time_snap )
		u = 0.0f;
	else if ( channel.times [ static_cast < size_t > ( high ) ] - time <= key_time_snap )
		u = 1.0f;

	if ( channel.mode == key_mode_step ) {

		copy ( value ( u >= 1.0f ? high : low, middle ) );

		return;

	}

	if ( channel.mode == key_mode_cubic ) {

		float u2 = u * u;
		float u3 = u2 * u;
		const float* p0 = value ( low, 1 );
		const float* m0 = value ( low, 2 );
		const float* p1 = value ( high, 1 );
		const float* m1 = value ( high, 0 );

		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = ( 2.0f * u3 - 3.0f * u2 + 1.0f ) * p0 [ k ] + ( u3 - 2.0f * u2 + u ) * span * m0 [ k ] + ( -2.0f * u3 + 3.0f * u2 ) * p1 [ k ] + ( u3 - u2 ) * span * m1 [ k ];

	} else if ( width == 4 ) {

		slerp ( value ( low, 0 ), value ( high, 0 ), u, out );

		return;

	} else
		for ( int32_t k = 0; k < width; k++ )
			out [ k ] = value ( low, 0 ) [ k ] + ( value ( high, 0 ) [ k ] - value ( low, 0 ) [ k ] ) * u;

	if ( width == 4 ) {

		float length = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] + out [ 3 ] * out [ 3 ] );

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] = length > 1e-12f ? out [ k ] / length : ( k == 3 ? 1.0f : 0.0f );

	}

}

bool assets::bake_key_motion ( const base::list < nm_transform >& rest, const base::list < key_channel >& channels, float step, key_motion& out, base::text& problem ) {

	float start = 1e30f;
	float end = -1e30f;

	for ( const key_channel& channel : channels ) {

		if ( channel.times.empty ( ) || channel.node < 0 || channel.node >= rest.count ( ) )
			continue;

		start = base::min ( start, channel.times [ 0 ] );
		end = base::max ( end, channel.times [ static_cast < size_t > ( channel.times.count ( ) - 1 ) ] );
		out.channels++;

	}

	if ( !out.channels || step <= 0.0f ) {

		problem.set ( L"the animation moves no node" );

		return false;

	}

	out.duration = end - start;
	out.frames = static_cast < int32_t > ( out.duration / step + 0.5f ) + 1;

	if ( out.frames > key_frame_limit ) {

		problem.set ( L"the animation is too long" );

		return false;

	}

	out.poses.clear ( );
	out.poses.reserve ( out.frames * rest.count ( ) );

	for ( int32_t f = 0; f < out.frames; f++ ) {

		int32_t first = out.poses.count ( );
		float time = base::min ( start + static_cast < float > ( f ) * step, end );

		for ( const nm_transform& pose : rest )
			out.poses.push ( pose );

		for ( const key_channel& channel : channels ) {

			if ( channel.times.empty ( ) || channel.node < 0 || channel.node >= rest.count ( ) )
				continue;

			nm_transform& pose = out.poses [ static_cast < size_t > ( first + channel.node ) ];
			float value [ 4 ] = { };

			sample_key_channel ( channel, time, value );

			if ( channel.path == key_path_translation )
				for ( int32_t k = 0; k < 3; k++ )
					pose.translation [ k ] = value [ k ];
			else if ( channel.path == key_path_rotation )
				for ( int32_t k = 0; k < 4; k++ )
					pose.rotation [ k ] = value [ k ];
			else
				pose.scale = ( value [ 0 ] + value [ 1 ] + value [ 2 ] ) / 3.0f;

		}

	}

	return true;

}