#include "render/trace/scene/scene.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

float render::srgb_to_linear ( float value ) {

	return value <= 0.04045f ? value / 12.92f : math::pow ( ( value + 0.055f ) / 1.055f, 2.4f );

}

float render::linear_to_srgb ( float value ) {

	value = math::saturate ( value );

	return value <= 0.0031308f ? value * 12.92f : 1.055f * math::pow ( value, 1.0f / 2.4f ) - 0.055f;

}

int32_t render::add_trace_texture ( trace_scene& scene, const uint8_t* rgba, int32_t width, int32_t height, bool linear ) {

	if ( !rgba || width < 1 || height < 1 )
		return -1;

	float table [ 256 ] = { };

	for ( int32_t i = 0; i < 256; i++ )
		table [ i ] = linear ? static_cast < float > ( i ) / 255.0f : srgb_to_linear ( static_cast < float > ( i ) / 255.0f );

	trace_texture& made = scene.textures.emplace ( );
	size_t total = static_cast < size_t > ( width ) * static_cast < size_t > ( height );

	made.width = width;
	made.height = height;
	made.texels.resize ( total * 4 );

	for ( size_t i = 0; i < total; i++ ) {

		for ( int32_t k = 0; k < 3; k++ )
			made.texels [ i * 4 + static_cast < size_t > ( k ) ] = table [ rgba [ i * 4 + static_cast < size_t > ( k ) ] ];

		made.texels [ i * 4 + 3 ] = static_cast < float > ( rgba [ i * 4 + 3 ] ) / 255.0f;

	}

	return scene.textures.count ( ) - 1;

}

void render::sample_trace_texture ( const trace_texture& texture, float u, float v, float* rgba ) {

	if ( texture.width < 1 || texture.height < 1 ) {

		for ( int32_t k = 0; k < 4; k++ )
			rgba [ k ] = 1.0f;

		return;

	}

	float x = ( u - math::floor ( u ) ) * static_cast < float > ( texture.width ) - 0.5f;
	float y = ( v - math::floor ( v ) ) * static_cast < float > ( texture.height ) - 0.5f;
	int32_t x0 = math::floor_int ( x );
	int32_t y0 = math::floor_int ( y );
	float fx = x - static_cast < float > ( x0 );
	float fy = y - static_cast < float > ( y0 );
	int32_t xs [ 2 ] = { ( x0 % texture.width + texture.width ) % texture.width, ( ( x0 + 1 ) % texture.width + texture.width ) % texture.width };
	int32_t ys [ 2 ] = { ( y0 % texture.height + texture.height ) % texture.height, ( ( y0 + 1 ) % texture.height + texture.height ) % texture.height };
	float weights [ 4 ] = { ( 1.0f - fx ) * ( 1.0f - fy ), fx * ( 1.0f - fy ), ( 1.0f - fx ) * fy, fx * fy };

	for ( int32_t k = 0; k < 4; k++ )
		rgba [ k ] = 0.0f;

	for ( int32_t corner = 0; corner < 4; corner++ ) {

		size_t at = ( static_cast < size_t > ( ys [ corner >> 1 ] ) * static_cast < size_t > ( texture.width ) + static_cast < size_t > ( xs [ corner & 1 ] ) ) * 4;

		for ( int32_t k = 0; k < 4; k++ )
			rgba [ k ] += texture.texels [ at + static_cast < size_t > ( k ) ] * weights [ corner ];

	}

}

void render::decode_trace_normal ( const float* texel, int32_t mode, float* out ) {

	float x = texel [ 0 ] * 2.0f - 1.0f;
	float y = texel [ 1 ] * 2.0f - 1.0f;
	float z = 1.0f;

	if ( mode == 2 ) {

		float px = ( x + y ) * 0.5f;
		float py = ( x - y ) * 0.5f;

		x = px;
		y = py;
		z = 1.0f - math::abs ( px ) - math::abs ( py );

	} else if ( mode == 1 )
		z = math::sqrt ( math::saturate ( 1.0f - x * x - y * y ) );
	else
		z = texel [ 2 ] * 2.0f - 1.0f;

	float length = math::sqrt ( x * x + y * y + z * z );

	out [ 0 ] = length > 1e-6f ? x / length : 0.0f;
	out [ 1 ] = length > 1e-6f ? y / length : 0.0f;
	out [ 2 ] = length > 1e-6f ? z / length : 1.0f;

}

int32_t render::trace_triangle_count ( const trace_scene& scene ) {

	return scene.indices.count ( ) / 3;

}

void render::trace_bounds ( const trace_scene& scene, float* low, float* high ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] = trace_far;
		high [ k ] = -trace_far;

	}

	for ( uint32_t index : scene.indices ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float value = scene.positions [ static_cast < size_t > ( index ) * 3 + static_cast < size_t > ( k ) ];

			low [ k ] = base::min ( low [ k ], value );
			high [ k ] = base::max ( high [ k ], value );

		}

	}

}