#include "plugins/materials/tools/source/source.h"
#include "assets/texture/texture.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool materials::preview_source::is_color_texture ( const wchar_t* texture ) const {

	if ( !texture || !color_texture.get ( ) || !*color_texture.get ( ) )
		return false;

	int32_t length = base::text_length ( texture );
	int32_t wanted = base::text_length ( color_texture.get ( ) );

	if ( base::ends_with_folded ( texture, L"_c" ) )
		length -= 2;

	return length == wanted && base::starts_with ( texture, length, color_texture.get ( ) );

}

bool materials::preview_source::read_map ( const wchar_t* texture, stage::model_map& out ) {

	if ( !is_color_texture ( texture ) )
		return archive && archive->read_map ( texture, out );

	out = stage::model_map ( );

	base::list < uint8_t > compiled;
	assets::vtex_layout layout;
	assets::texture_image image;
	base::text problem;

	if ( !read_bytes ( base::writer ( ).add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ), compiled ) || !assets::read_vtex_layout ( compiled.data ( ), static_cast < uint64_t > ( compiled.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > preview_texture_limit )
		mip++;

	if ( !assets::decode_vtex_image ( compiled.data ( ), static_cast < uint64_t > ( compiled.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = preview_bgra_format;
	tint_pixels ( out.pixels );

	return !out.pixels.empty ( );

}

void materials::preview_source::tint_pixels ( base::list < uint8_t >& pixels ) const {

	const float order [ 3 ] = { tint [ 2 ], tint [ 1 ], tint [ 0 ] };

	for ( int32_t at = 0; at + 3 < pixels.count ( ); at += 4 ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			float value = static_cast < float > ( pixels [ static_cast < size_t > ( at + c ) ] ) * base::clamp ( order [ c ], 0.0f, 1.0f );

			pixels [ static_cast < size_t > ( at + c ) ] = static_cast < uint8_t > ( value + 0.5f );

		}

	}

}

bool materials::preview_source::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	if ( path && material.get ( ) && *material.get ( ) && base::same_text ( path, material.get ( ) ) && !bytes.empty ( ) ) {

		out = bytes;

		return true;

	}

	return archive && archive->read_bytes ( path, out );

}

void materials::build_preview_sphere ( const wchar_t* material, assets::model_mesh& out ) {

	constexpr int32_t around = 64;
	constexpr int32_t down = 32;
	constexpr float radius = 32.0f;

	out = assets::model_mesh ( );

	for ( int32_t v = 0; v <= down; v++ ) {

		float pitch = 3.14159265f * static_cast < float > ( v ) / static_cast < float > ( down );
		float ring_sine = 0.0f;
		float ring_cosine = 1.0f;

		math::sin_cos ( pitch, ring_sine, ring_cosine );

		for ( int32_t u = 0; u <= around; u++ ) {

			float yaw = 6.2831853f * static_cast < float > ( u ) / static_cast < float > ( around );
			float sine = 0.0f;
			float cosine = 1.0f;
			assets::model_vertex& vertex = out.vertices.emplace ( );

			math::sin_cos ( yaw, sine, cosine );
			vertex.normal [ 0 ] = ring_sine * cosine;
			vertex.normal [ 1 ] = ring_cosine;
			vertex.normal [ 2 ] = ring_sine * sine;

			for ( int32_t i = 0; i < 3; i++ )
				vertex.position [ i ] = vertex.normal [ i ] * radius;

			vertex.uv [ 0 ] = static_cast < float > ( u ) / static_cast < float > ( around ) * 2.0f;
			vertex.uv [ 1 ] = static_cast < float > ( v ) / static_cast < float > ( down );
			vertex.weights [ 0 ] = 1.0f;

		}

	}

	for ( int32_t v = 0; v < down; v++ ) {

		for ( int32_t u = 0; u < around; u++ ) {

			uint32_t a = static_cast < uint32_t > ( v * ( around + 1 ) + u );
			uint32_t b = a + static_cast < uint32_t > ( around + 1 );

			out.indices.push ( a );
			out.indices.push ( a + 1 );
			out.indices.push ( b );
			out.indices.push ( a + 1 );
			out.indices.push ( b + 1 );
			out.indices.push ( b );

		}

	}

	assets::model_part& part = out.parts.emplace ( );

	part.index_count = static_cast < uint32_t > ( out.indices.count ( ) );
	part.material.set ( material ? material : L"" );

	for ( int32_t i = 0; i < 3; i++ ) {

		out.low [ i ] = -radius;
		out.high [ i ] = radius;

	}

}