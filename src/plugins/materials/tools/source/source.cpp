#include "plugins/materials/tools/source/source.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool materials::preview_source::read_map ( const wchar_t* texture, stage::model_map& out ) {

	return archive && archive->read_map ( texture, out );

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