#include "plugins/particles/tools/thumbs/thumbs.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void particles::thumb_project ( const import_thumb& thumb, const float* position, float& u, float& v ) {

	float x = position [ 0 ] - thumb.center [ 0 ];
	float y = position [ 1 ] - thumb.center [ 1 ];
	float z = position [ 2 ] - thumb.center [ 2 ];
	float c = math::cos ( thumb_angle );
	float s = math::sin ( thumb_angle );

	u = x * c - y * s;
	v = -( z + ( x * s + y * c ) * 0.25f );

}

void particles::thumb_step ( import_thumb& thumb, double now ) {

	if ( !thumb.ok )
		return;

	double elapsed = thumb.clock > 0.0 ? base::min ( now - thumb.clock, 0.1 ) : 0.0;

	thumb.clock = now;
	thumb.carry += static_cast < float > ( elapsed );

	int32_t steps = 0;

	while ( thumb.carry >= assets::particle_step && steps < thumb_steps ) {

		assets::step_particle_scene ( thumb.scene, assets::particle_step );
		thumb.carry -= assets::particle_step;
		steps++;

	}

	if ( thumb.carry > assets::particle_step * static_cast < float > ( thumb_steps ) )
		thumb.carry = 0.0f;

	if ( ( thumb.scene.time > thumb_rest && assets::live_particles ( thumb.scene ) == 0 ) || thumb.scene.time > thumb_loop * 2.0f )
		assets::reset_particle_scene ( thumb.scene );

	float low [ 3 ] = { };
	float high [ 3 ] = { };
	int32_t count = 0;

	for ( const assets::particle_instance& instance : thumb.scene.instances ) {

		for ( const assets::particle& item : instance.particles ) {

			for ( int32_t i = 0; i < 3; i++ ) {

				float tail = item.position [ i ] - item.velocity [ i ] * item.trail;
				float least = base::min ( item.position [ i ] - item.radius, tail );
				float most = base::max ( item.position [ i ] + item.radius, tail );

				low [ i ] = count ? base::min ( low [ i ], least ) : least;
				high [ i ] = count ? base::max ( high [ i ], most ) : most;

			}

			count++;

		}

	}

	if ( !count )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		thumb.low [ i ] = thumb.spanned ? base::min ( thumb.low [ i ] + ( low [ i ] - thumb.low [ i ] ) * thumb_shrink, low [ i ] ) : low [ i ];
		thumb.high [ i ] = thumb.spanned ? base::max ( thumb.high [ i ] + ( high [ i ] - thumb.high [ i ] ) * thumb_shrink, high [ i ] ) : high [ i ];

	}

	thumb.spanned = true;

	float reach = 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		reach = base::max ( reach, ( thumb.high [ i ] - thumb.low [ i ] ) * 0.5f );
		thumb.center [ i ] = ( thumb.low [ i ] + thumb.high [ i ] ) * 0.5f;

	}

	thumb.reach = base::max ( reach, 4.0f );

}