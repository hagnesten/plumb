#include "render/camera/camera.h"
#include "base/math/math.h"

void render::multiply_matrix ( const float* a, const float* b, float* out ) {

	for ( int32_t row = 0; row < 4; row++ ) {

		for ( int32_t column = 0; column < 4; column++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				sum += a [ row * 4 + k ] * b [ k * 4 + column ];

			out [ row * 4 + column ] = sum;

		}

	}

}

void render::orbit_matrix ( const orbit_camera& camera, float aspect, float near_plane, float far_plane, float* matrix, float* eye ) {

	float cos_pitch = math::cos ( camera.pitch );

	eye [ 0 ] = camera.center [ 0 ] + camera.distance * cos_pitch * math::sin ( camera.yaw );
	eye [ 1 ] = camera.center [ 1 ] + camera.distance * math::sin ( camera.pitch );
	eye [ 2 ] = camera.center [ 2 ] + camera.distance * cos_pitch * math::cos ( camera.yaw );

	float z [ 3 ] = { camera.center [ 0 ] - eye [ 0 ], camera.center [ 1 ] - eye [ 1 ], camera.center [ 2 ] - eye [ 2 ] };
	float length = math::sqrt ( z [ 0 ] * z [ 0 ] + z [ 1 ] * z [ 1 ] + z [ 2 ] * z [ 2 ] );

	for ( int32_t i = 0; i < 3; i++ )
		z [ i ] /= length > 0.0f ? length : 1.0f;

	float up [ 3 ] = { 0.0f, 1.0f, 0.0f };
	float x [ 3 ] = { up [ 1 ] * z [ 2 ] - up [ 2 ] * z [ 1 ], up [ 2 ] * z [ 0 ] - up [ 0 ] * z [ 2 ], up [ 0 ] * z [ 1 ] - up [ 1 ] * z [ 0 ] };

	length = math::sqrt ( x [ 0 ] * x [ 0 ] + x [ 1 ] * x [ 1 ] + x [ 2 ] * x [ 2 ] );

	for ( int32_t i = 0; i < 3; i++ )
		x [ i ] /= length > 0.0f ? length : 1.0f;

	float y [ 3 ] = { z [ 1 ] * x [ 2 ] - z [ 2 ] * x [ 1 ], z [ 2 ] * x [ 0 ] - z [ 0 ] * x [ 2 ], z [ 0 ] * x [ 1 ] - z [ 1 ] * x [ 0 ] };
	float view [ 16 ] = {
		x [ 0 ], y [ 0 ], z [ 0 ], 0.0f,
		x [ 1 ], y [ 1 ], z [ 1 ], 0.0f,
		x [ 2 ], y [ 2 ], z [ 2 ], 0.0f,
		-( x [ 0 ] * eye [ 0 ] + x [ 1 ] * eye [ 1 ] + x [ 2 ] * eye [ 2 ] ), -( y [ 0 ] * eye [ 0 ] + y [ 1 ] * eye [ 1 ] + y [ 2 ] * eye [ 2 ] ), -( z [ 0 ] * eye [ 0 ] + z [ 1 ] * eye [ 1 ] + z [ 2 ] * eye [ 2 ] ), 1.0f
	};
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, half_sine, half_cosine );

	float scale_y = half_sine > 0.0f ? half_cosine / half_sine : 1.0f;
	float scale_x = scale_y / ( aspect > 0.0f ? aspect : 1.0f );
	float depth = far_plane / ( far_plane - near_plane );
	float projection [ 16 ] = {
		scale_x, 0.0f, 0.0f, 0.0f,
		0.0f, scale_y, 0.0f, 0.0f,
		0.0f, 0.0f, depth, 1.0f,
		0.0f, 0.0f, -near_plane * depth, 0.0f
	};

	multiply_matrix ( view, projection, matrix );

}