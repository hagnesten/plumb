#include "assets/ik/ik.h"
#include "base/math/math.h"

void assets::rotate_vector ( const float* axis, float angle, const float* in, float* out ) {

	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( angle, sine, cosine );

	float dot = axis [ 0 ] * in [ 0 ] + axis [ 1 ] * in [ 1 ] + axis [ 2 ] * in [ 2 ];
	float cross [ 3 ] = { axis [ 1 ] * in [ 2 ] - axis [ 2 ] * in [ 1 ], axis [ 2 ] * in [ 0 ] - axis [ 0 ] * in [ 2 ], axis [ 0 ] * in [ 1 ] - axis [ 1 ] * in [ 0 ] };
	float result [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ )
		result [ k ] = in [ k ] * cosine + cross [ k ] * sine + axis [ k ] * dot * ( 1.0f - cosine );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = result [ k ];

}

bool assets::arc_between ( const float* from, const float* to, float* axis, float& angle ) {

	float a = math::sqrt ( from [ 0 ] * from [ 0 ] + from [ 1 ] * from [ 1 ] + from [ 2 ] * from [ 2 ] );
	float b = math::sqrt ( to [ 0 ] * to [ 0 ] + to [ 1 ] * to [ 1 ] + to [ 2 ] * to [ 2 ] );

	if ( a < 1e-6f || b < 1e-6f )
		return false;

	float dot = ( from [ 0 ] * to [ 0 ] + from [ 1 ] * to [ 1 ] + from [ 2 ] * to [ 2 ] ) / ( a * b );
	float cross [ 3 ] = { from [ 1 ] * to [ 2 ] - from [ 2 ] * to [ 1 ], from [ 2 ] * to [ 0 ] - from [ 0 ] * to [ 2 ], from [ 0 ] * to [ 1 ] - from [ 1 ] * to [ 0 ] };
	float length = math::sqrt ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] );

	dot = base::clamp ( dot, -1.0f, 1.0f );

	if ( length < 1e-7f ) {

		if ( dot > 0.0f ) {

			axis [ 0 ] = 1.0f;
			axis [ 1 ] = 0.0f;
			axis [ 2 ] = 0.0f;
			angle = 0.0f;

			return true;

		}

		float helper [ 3 ] = { math::abs ( from [ 0 ] ) < 0.9f * a ? 1.0f : 0.0f, math::abs ( from [ 0 ] ) < 0.9f * a ? 0.0f : 1.0f, 0.0f };
		float side [ 3 ] = { from [ 1 ] * helper [ 2 ] - from [ 2 ] * helper [ 1 ], from [ 2 ] * helper [ 0 ] - from [ 0 ] * helper [ 2 ], from [ 0 ] * helper [ 1 ] - from [ 1 ] * helper [ 0 ] };
		float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			axis [ k ] = side [ k ] / side_length;

		angle = 3.14159265f;

		return true;

	}

	for ( int32_t k = 0; k < 3; k++ )
		axis [ k ] = cross [ k ] / length;

	angle = math::acos ( dot );

	return true;

}

void assets::rotate_subtree ( const model_mesh& mesh, base::list < float >& world, int32_t bone, const float* pivot, const float* axis, float angle ) {

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		bool inside = false;

		for ( int32_t at = b; at >= 0 && !inside; at = mesh.bones [ static_cast < size_t > ( at ) ].parent )
			inside = at == bone;

		if ( !inside )
			continue;

		float* m = world.data ( ) + static_cast < size_t > ( b ) * 16;

		for ( int32_t row = 0; row < 3; row++ )
			rotate_vector ( axis, angle, m + row * 4, m + row * 4 );

		float offset [ 3 ] = { m [ 12 ] - pivot [ 0 ], m [ 13 ] - pivot [ 1 ], m [ 14 ] - pivot [ 2 ] };

		rotate_vector ( axis, angle, offset, offset );

		for ( int32_t k = 0; k < 3; k++ )
			m [ 12 + k ] = offset [ k ] + pivot [ k ];

	}

}

bool assets::solve_two_bone ( const model_mesh& mesh, base::list < float >& world, int32_t end, const float* target, float* reached ) {

	if ( end < 0 || end >= mesh.bones.count ( ) || world.count ( ) < mesh.bones.count ( ) * 16 )
		return false;

	int32_t mid = mesh.bones [ static_cast < size_t > ( end ) ].parent;
	int32_t root = mid >= 0 ? mesh.bones [ static_cast < size_t > ( mid ) ].parent : -1;

	if ( mid < 0 || root < 0 )
		return false;

	float a [ 3 ] = { };
	float b [ 3 ] = { };
	float c [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		a [ k ] = world [ static_cast < size_t > ( root * 16 + 12 + k ) ];
		b [ k ] = world [ static_cast < size_t > ( mid * 16 + 12 + k ) ];
		c [ k ] = world [ static_cast < size_t > ( end * 16 + 12 + k ) ];

	}

	float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float bc [ 3 ] = { c [ 0 ] - b [ 0 ], c [ 1 ] - b [ 1 ], c [ 2 ] - b [ 2 ] };
	float at [ 3 ] = { target [ 0 ] - a [ 0 ], target [ 1 ] - a [ 1 ], target [ 2 ] - a [ 2 ] };
	float upper = math::sqrt ( ab [ 0 ] * ab [ 0 ] + ab [ 1 ] * ab [ 1 ] + ab [ 2 ] * ab [ 2 ] );
	float lower = math::sqrt ( bc [ 0 ] * bc [ 0 ] + bc [ 1 ] * bc [ 1 ] + bc [ 2 ] * bc [ 2 ] );
	float wanted = math::sqrt ( at [ 0 ] * at [ 0 ] + at [ 1 ] * at [ 1 ] + at [ 2 ] * at [ 2 ] );

	if ( upper < 1e-5f || lower < 1e-5f || wanted < 1e-5f )
		return false;

	wanted = base::clamp ( wanted, math::abs ( upper - lower ) + 1e-4f, upper + lower - 1e-4f );

	float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float current = math::sqrt ( ac [ 0 ] * ac [ 0 ] + ac [ 1 ] * ac [ 1 ] + ac [ 2 ] * ac [ 2 ] );
	float bend_axis [ 3 ] = { ab [ 1 ] * bc [ 2 ] - ab [ 2 ] * bc [ 1 ], ab [ 2 ] * bc [ 0 ] - ab [ 0 ] * bc [ 2 ], ab [ 0 ] * bc [ 1 ] - ab [ 1 ] * bc [ 0 ] };
	float bend_length = math::sqrt ( bend_axis [ 0 ] * bend_axis [ 0 ] + bend_axis [ 1 ] * bend_axis [ 1 ] + bend_axis [ 2 ] * bend_axis [ 2 ] );

	if ( bend_length < 1e-6f ) {

		float scratch = 0.0f;
		float helper [ 3 ] = { 0.0f, 1.0f, 0.0f };

		if ( !arc_between ( ab, helper, bend_axis, scratch ) || math::abs ( scratch ) < 1e-4f ) {

			bend_axis [ 0 ] = 0.0f;
			bend_axis [ 1 ] = 0.0f;
			bend_axis [ 2 ] = 1.0f;

		}

	} else
		for ( int32_t k = 0; k < 3; k++ )
			bend_axis [ k ] /= bend_length;

	float cos_now = base::clamp ( ( upper * upper + lower * lower - current * current ) / ( 2.0f * upper * lower ), -1.0f, 1.0f );
	float cos_want = base::clamp ( ( upper * upper + lower * lower - wanted * wanted ) / ( 2.0f * upper * lower ), -1.0f, 1.0f );

	rotate_subtree ( mesh, world, end, b, bend_axis, math::acos ( cos_now ) - math::acos ( cos_want ) );

	for ( int32_t k = 0; k < 3; k++ )
		c [ k ] = world [ static_cast < size_t > ( end * 16 + 12 + k ) ];

	float reach [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float axis [ 3 ] = { };
	float angle = 0.0f;

	if ( arc_between ( reach, at, axis, angle ) )
		rotate_subtree ( mesh, world, mid, a, axis, angle );

	for ( int32_t k = 0; k < 3 && reached; k++ )
		reached [ k ] = world [ static_cast < size_t > ( end * 16 + 12 + k ) ];

	return true;

}

float assets::aim_error ( const base::list < float >& world, int32_t end, const float* local_origin, const float* local_axis, const float* target ) {

	const float* m = world.data ( ) + static_cast < size_t > ( end ) * 16;
	float origin [ 3 ] = { };
	float facing [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		origin [ k ] = local_origin [ 0 ] * m [ k ] + local_origin [ 1 ] * m [ 4 + k ] + local_origin [ 2 ] * m [ 8 + k ] + m [ 12 + k ];
		facing [ k ] = local_axis [ 0 ] * m [ k ] + local_axis [ 1 ] * m [ 4 + k ] + local_axis [ 2 ] * m [ 8 + k ];

	}

	float toward [ 3 ] = { target [ 0 ] - origin [ 0 ], target [ 1 ] - origin [ 1 ], target [ 2 ] - origin [ 2 ] };
	float axis [ 3 ] = { };
	float angle = 0.0f;

	return arc_between ( facing, toward, axis, angle ) ? angle : 0.0f;

}

bool assets::solve_aim ( const model_mesh& mesh, base::list < float >& world, int32_t end, int32_t chain, const float* local_origin, const float* local_axis, const float* target, float* error ) {

	if ( end < 0 || end >= mesh.bones.count ( ) || world.count ( ) < mesh.bones.count ( ) * 16 || chain < 1 )
		return false;

	int32_t bones [ aim_chain_limit ] = { };
	int32_t count = 0;

	for ( int32_t at = end; at >= 0 && count < chain && count < aim_chain_limit; at = mesh.bones [ static_cast < size_t > ( at ) ].parent ) {

		bones [ count++ ] = at;

		if ( mesh.bones [ static_cast < size_t > ( at ) ].parent >= at )
			break;

	}

	for ( int32_t pass = 0; pass < aim_passes; pass++ ) {

		for ( int32_t j = count - 1; j >= 0; j-- ) {

			const float* e = world.data ( ) + static_cast < size_t > ( end ) * 16;
			const float* b = world.data ( ) + static_cast < size_t > ( bones [ j ] ) * 16;
			float origin [ 3 ] = { };
			float facing [ 3 ] = { };
			float pivot [ 3 ] = { b [ 12 ], b [ 13 ], b [ 14 ] };

			for ( int32_t k = 0; k < 3; k++ ) {

				origin [ k ] = local_origin [ 0 ] * e [ k ] + local_origin [ 1 ] * e [ 4 + k ] + local_origin [ 2 ] * e [ 8 + k ] + e [ 12 + k ];
				facing [ k ] = local_axis [ 0 ] * e [ k ] + local_axis [ 1 ] * e [ 4 + k ] + local_axis [ 2 ] * e [ 8 + k ];

			}

			float toward [ 3 ] = { target [ 0 ] - origin [ 0 ], target [ 1 ] - origin [ 1 ], target [ 2 ] - origin [ 2 ] };
			float from_pivot [ 3 ] = { target [ 0 ] - pivot [ 0 ], target [ 1 ] - pivot [ 1 ], target [ 2 ] - pivot [ 2 ] };
			float reach = math::sqrt ( from_pivot [ 0 ] * from_pivot [ 0 ] + from_pivot [ 1 ] * from_pivot [ 1 ] + from_pivot [ 2 ] * from_pivot [ 2 ] );
			float axis [ 3 ] = { };
			float angle = 0.0f;

			if ( reach < 1e-4f || !arc_between ( facing, toward, axis, angle ) )
				continue;

			float share = pass == aim_passes - 1 || j == 0 ? 1.0f : 1.0f / static_cast < float > ( j + 1 );

			rotate_subtree ( mesh, world, bones [ j ], pivot, axis, angle * share );

		}

		if ( aim_error ( world, end, local_origin, local_axis, target ) < 1e-5f )
			break;

	}

	if ( error )
		*error = aim_error ( world, end, local_origin, local_axis, target );

	return true;

}

bool assets::solve_look_at ( const model_mesh& mesh, base::list < float >& world, int32_t bone, const float* target, const float* local_axis ) {

	if ( bone < 0 || bone >= mesh.bones.count ( ) || world.count ( ) < mesh.bones.count ( ) * 16 )
		return false;

	const float* m = world.data ( ) + static_cast < size_t > ( bone ) * 16;
	float facing [ 3 ] = { };
	float toward [ 3 ] = { target [ 0 ] - m [ 12 ], target [ 1 ] - m [ 13 ], target [ 2 ] - m [ 14 ] };
	float pivot [ 3 ] = { m [ 12 ], m [ 13 ], m [ 14 ] };

	for ( int32_t k = 0; k < 3; k++ )
		facing [ k ] = local_axis [ 0 ] * m [ k ] + local_axis [ 1 ] * m [ 4 + k ] + local_axis [ 2 ] * m [ 8 + k ];

	float axis [ 3 ] = { };
	float angle = 0.0f;

	if ( !arc_between ( facing, toward, axis, angle ) )
		return false;

	rotate_subtree ( mesh, world, bone, pivot, axis, angle );

	return true;

}