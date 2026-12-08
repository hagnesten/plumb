#include "assets/normals/normals.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/math/math.h"

void assets::octahedral_decode ( float x, float y, float* out ) {

	float z = 1.0f - math::abs ( x ) - math::abs ( y );

	if ( z < 0.0f ) {

		float nx = ( 1.0f - math::abs ( y ) ) * ( x >= 0.0f ? 1.0f : -1.0f );
		float ny = ( 1.0f - math::abs ( x ) ) * ( y >= 0.0f ? 1.0f : -1.0f );

		x = nx;
		y = ny;

	}

	float length = math::sqrt ( x * x + y * y + z * z );

	out [ 0 ] = length > 0.0f ? x / length : 0.0f;
	out [ 1 ] = length > 0.0f ? y / length : 0.0f;
	out [ 2 ] = length > 0.0f ? z / length : 1.0f;

}

void assets::octahedral_encode ( const float* normal, float& x, float& y ) {

	float total = math::abs ( normal [ 0 ] ) + math::abs ( normal [ 1 ] ) + math::abs ( normal [ 2 ] );

	if ( total <= 0.0f ) {

		x = 0.0f;
		y = 0.0f;

		return;

	}

	x = normal [ 0 ] / total;
	y = normal [ 1 ] / total;

	if ( normal [ 2 ] < 0.0f ) {

		float nx = ( 1.0f - math::abs ( y ) ) * ( x >= 0.0f ? 1.0f : -1.0f );
		float ny = ( 1.0f - math::abs ( x ) ) * ( y >= 0.0f ? 1.0f : -1.0f );

		x = nx;
		y = ny;

	}

}

void assets::tangent_basis ( const float* normal, float* first, float* second ) {

	float up [ 3 ] = { 0.0f, 0.0f, 1.0f };

	if ( math::abs ( normal [ 2 ] ) > 0.9f ) {

		up [ 0 ] = 1.0f;
		up [ 2 ] = 0.0f;

	}

	first [ 0 ] = up [ 1 ] * normal [ 2 ] - up [ 2 ] * normal [ 1 ];
	first [ 1 ] = up [ 2 ] * normal [ 0 ] - up [ 0 ] * normal [ 2 ];
	first [ 2 ] = up [ 0 ] * normal [ 1 ] - up [ 1 ] * normal [ 0 ];

	float length = math::sqrt ( first [ 0 ] * first [ 0 ] + first [ 1 ] * first [ 1 ] + first [ 2 ] * first [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		first [ k ] = length > 0.0f ? first [ k ] / length : 0.0f;

	second [ 0 ] = normal [ 1 ] * first [ 2 ] - normal [ 2 ] * first [ 1 ];
	second [ 1 ] = normal [ 2 ] * first [ 0 ] - normal [ 0 ] * first [ 2 ];
	second [ 2 ] = normal [ 0 ] * first [ 1 ] - normal [ 1 ] * first [ 0 ];

}

void assets::decode_packed_frame ( uint32_t value, float* normal, float* tangent, float& sign ) {

	uint32_t t_bits = ( value >> 1 ) & 0x7FF;
	uint32_t x_bits = ( value >> 12 ) & 0x3FF;
	uint32_t y_bits = ( value >> 22 ) & 0x3FF;

	sign = ( value & 1 ) ? -1.0f : 1.0f;
	octahedral_decode ( static_cast < float > ( x_bits ) / 1023.0f * 2.0f - 1.0f, static_cast < float > ( y_bits ) / 1023.0f * 2.0f - 1.0f, normal );

	float first [ 3 ] = { };
	float second [ 3 ] = { };
	float angle = static_cast < float > ( t_bits ) / 2047.0f * 6.2831853f;
	float s = 0.0f;
	float c = 1.0f;

	tangent_basis ( normal, first, second );
	math::sin_cos ( angle, s, c );

	for ( int32_t k = 0; k < 3; k++ )
		tangent [ k ] = first [ k ] * c + second [ k ] * s;

}

uint32_t assets::encode_packed_frame ( const float* normal, const float* tangent, float sign ) {

	float x = 0.0f;
	float y = 0.0f;

	octahedral_encode ( normal, x, y );

	uint32_t x_bits = static_cast < uint32_t > ( base::clamp ( static_cast < int32_t > ( math::round ( ( x + 1.0f ) * 0.5f * 1023.0f ) ), 0, 1023 ) );
	uint32_t y_bits = static_cast < uint32_t > ( base::clamp ( static_cast < int32_t > ( math::round ( ( y + 1.0f ) * 0.5f * 1023.0f ) ), 0, 1023 ) );
	float decoded [ 3 ] = { };
	float first [ 3 ] = { };
	float second [ 3 ] = { };

	octahedral_decode ( static_cast < float > ( x_bits ) / 1023.0f * 2.0f - 1.0f, static_cast < float > ( y_bits ) / 1023.0f * 2.0f - 1.0f, decoded );
	tangent_basis ( decoded, first, second );

	float along = tangent [ 0 ] * first [ 0 ] + tangent [ 1 ] * first [ 1 ] + tangent [ 2 ] * first [ 2 ];
	float across = tangent [ 0 ] * second [ 0 ] + tangent [ 1 ] * second [ 1 ] + tangent [ 2 ] * second [ 2 ];
	float angle = math::atan2 ( across, along );

	if ( angle < 0.0f )
		angle += 6.2831853f;

	uint32_t t_bits = static_cast < uint32_t > ( static_cast < int32_t > ( math::round ( angle / 6.2831853f * 2047.0f ) ) % 2048 );

	return ( sign < 0.0f ? 1u : 0u ) | ( t_bits << 1 ) | ( x_bits << 12 ) | ( y_bits << 22 );

}

void assets::decode_compressed_pair ( uint8_t a, uint8_t b, float* out ) {

	float x = static_cast < float > ( a ) - 128.0f;
	float y = static_cast < float > ( b ) - 128.0f;
	float z_negative = x < 0.0f ? 1.0f : 0.0f;
	float t_negative = y < 0.0f ? 1.0f : 0.0f;
	float z_sign = 1.0f - 2.0f * z_negative;
	float t_sign = 1.0f - 2.0f * t_negative;

	x = x * z_sign - z_negative - 64.0f;
	y = y * t_sign - t_negative - 64.0f;

	float x_negative = x < 0.0f ? 1.0f : 0.0f;
	float y_negative = y < 0.0f ? 1.0f : 0.0f;
	float x_sign = 1.0f - 2.0f * x_negative;
	float y_sign = 1.0f - 2.0f * y_negative;

	x = ( x * x_sign - x_negative ) / 63.0f;
	y = ( y * y_sign - y_negative ) / 63.0f;

	float z = 1.0f - x - y;
	float length = math::sqrt ( x * x + y * y + z * z );

	out [ 0 ] = length > 0.0f ? x / length * x_sign : 0.0f;
	out [ 1 ] = length > 0.0f ? y / length * y_sign : 0.0f;
	out [ 2 ] = length > 0.0f ? z / length * z_sign : 1.0f;

}

void assets::encode_compressed_pair ( const float* normal, uint8_t& a, uint8_t& b ) {

	float total = math::abs ( normal [ 0 ] ) + math::abs ( normal [ 1 ] ) + math::abs ( normal [ 2 ] );
	float x = total > 0.0f ? math::abs ( normal [ 0 ] ) / total : 0.0f;
	float y = total > 0.0f ? math::abs ( normal [ 1 ] ) / total : 0.0f;
	int32_t x_magnitude = base::clamp ( static_cast < int32_t > ( math::round ( x * 63.0f ) ), 0, 63 );
	int32_t y_magnitude = base::clamp ( static_cast < int32_t > ( math::round ( y * 63.0f ) ), 0, 63 );
	int32_t t_x = normal [ 0 ] < 0.0f ? -x_magnitude - 1 : x_magnitude;
	int32_t t_y = normal [ 1 ] < 0.0f ? -y_magnitude - 1 : y_magnitude;
	int32_t u_x = t_x + 64;
	int32_t u_y = t_y + 64;
	int32_t stored_x = normal [ 2 ] < 0.0f ? -u_x - 1 : u_x;
	int32_t t_old = static_cast < int32_t > ( b ) - 128;
	int32_t stored_y = t_old < 0 ? -u_y - 1 : u_y;

	a = static_cast < uint8_t > ( stored_x + 128 );
	b = static_cast < uint8_t > ( stored_y + 128 );

}

bool assets::compressed_pair_canonical ( uint8_t a, uint8_t b ) {

	int32_t u = static_cast < int32_t > ( a ) - 128;
	int32_t w = static_cast < int32_t > ( b ) - 128;
	int32_t x = ( u < 0 ? -u - 1 : u ) - 64;
	int32_t y = ( w < 0 ? -w - 1 : w ) - 64;
	int32_t x_magnitude = x < 0 ? -x - 1 : x;
	int32_t y_magnitude = y < 0 ? -y - 1 : y;

	return x_magnitude + y_magnitude <= 63;

}

bool assets::decode_vertex_normal ( const uint8_t* vertex, int32_t offset, int32_t format, float* normal, float* tangent, float& sign ) {

	sign = 1.0f;

	if ( offset < 0 )
		return false;

	const uint8_t* at = vertex + offset;

	if ( format == format_r32_uint ) {

		uint32_t value = static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24;

		decode_packed_frame ( value, normal, tangent, sign );

		return true;

	}

	if ( format == format_rgba8_unorm || format == format_rgba8_uint ) {

		decode_compressed_pair ( at [ 0 ], at [ 1 ], normal );
		decode_compressed_pair ( at [ 2 ], at [ 3 ], tangent );
		sign = at [ 3 ] < 128 ? -1.0f : 1.0f;

		return true;

	}

	if ( format == format_float3 || format == format_float4 ) {

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t b = 0; b < 4; b++ )
				reinterpret_cast < uint8_t* > ( &normal [ k ] ) [ b ] = at [ k * 4 + b ];

		tangent [ 0 ] = 1.0f;
		tangent [ 1 ] = 0.0f;
		tangent [ 2 ] = 0.0f;

		return true;

	}

	return false;

}

bool assets::encode_vertex_normal ( uint8_t* vertex, int32_t offset, int32_t format, const float* normal, const float* tangent, float sign ) {

	if ( offset < 0 )
		return false;

	uint8_t* at = vertex + offset;

	if ( format == format_r32_uint ) {

		uint32_t value = encode_packed_frame ( normal, tangent, sign );

		for ( int32_t b = 0; b < 4; b++ )
			at [ b ] = static_cast < uint8_t > ( value >> ( b * 8 ) );

		return true;

	}

	if ( format == format_rgba8_unorm || format == format_rgba8_uint ) {

		at [ 3 ] = sign < 0.0f ? 0 : 255;
		encode_compressed_pair ( normal, at [ 0 ], at [ 1 ] );
		encode_compressed_pair ( tangent, at [ 2 ], at [ 3 ] );

		return true;

	}

	if ( format == format_float3 || format == format_float4 ) {

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t b = 0; b < 4; b++ )
				at [ k * 4 + b ] = reinterpret_cast < const uint8_t* > ( &normal [ k ] ) [ b ];

		return true;

	}

	return false;

}

void assets::geometric_normals ( const topology_mesh& mesh, base::list < float >& out ) {

	base::list < int32_t > canon;
	base::list < float > own;
	base::list < int32_t > heads;
	base::list < int32_t > next;
	int32_t face_count = mesh.triangles.count ( ) / 3;

	canonical_vertices ( mesh, canon );
	own.fill ( static_cast < size_t > ( mesh.vertex_count ) * 3, 0.0f );
	heads.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );
	next.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	for ( int32_t f = 0; f < face_count; f++ ) {

		float normal [ 3 ] = { };

		face_normal ( mesh, f, normal );

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t v = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];

			for ( int32_t axis = 0; axis < 3; axis++ )
				own [ static_cast < size_t > ( v ) * 3 + axis ] += normal [ axis ];

		}

	}

	for ( int32_t v = mesh.vertex_count - 1; v >= 0; v-- ) {

		int32_t c = canon [ static_cast < size_t > ( v ) ];

		next [ static_cast < size_t > ( v ) ] = heads [ static_cast < size_t > ( c ) ];
		heads [ static_cast < size_t > ( c ) ] = v;

	}

	out.clear ( );
	out.fill ( static_cast < size_t > ( mesh.vertex_count ) * 3, 0.0f );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		const float* mine = own.data ( ) + static_cast < size_t > ( v ) * 3;
		float* n = out.data ( ) + static_cast < size_t > ( v ) * 3;
		int32_t steps = 0;

		for ( int32_t u = heads [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ]; u >= 0 && steps < 256; u = next [ static_cast < size_t > ( u ) ], steps++ ) {

			const float* theirs = own.data ( ) + static_cast < size_t > ( u ) * 3;

			if ( u != v && mine [ 0 ] * theirs [ 0 ] + mine [ 1 ] * theirs [ 1 ] + mine [ 2 ] * theirs [ 2 ] <= 0.0f )
				continue;

			for ( int32_t axis = 0; axis < 3; axis++ )
				n [ axis ] += theirs [ axis ];

		}

		if ( mine [ 0 ] == 0.0f && mine [ 1 ] == 0.0f && mine [ 2 ] == 0.0f )
			for ( int32_t axis = 0; axis < 3; axis++ )
				n [ axis ] = 0.0f;

		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t axis = 0; axis < 3; axis++ )
			n [ axis ] = length > 0.0f ? n [ axis ] / length : 0.0f;

	}

}

int32_t assets::recompute_normals ( editable_doc& doc, const topology_call& call, const base::list < uint8_t >& which ) {

	base::list < mesh_vertex_data > vertex_list;
	topology_mesh mesh;

	if ( !read_mesh_vertices ( doc, call.mesh, vertex_list ) || !read_buffer_topology ( doc, call.mesh, call.vertex_buffer, mesh ) )
		return 0;

	mesh_vertex_data* data = nullptr;

	for ( mesh_vertex_data& candidate : vertex_list )
		if ( candidate.buffer == call.vertex_buffer )
			data = &candidate;

	if ( !data || data->normal_offset < 0 )
		return 0;

	base::list < float > geometric;
	base::list < uint8_t > used;
	int32_t written = 0;

	geometric_normals ( mesh, geometric );
	used.fill ( static_cast < size_t > ( data->count ), 0 );

	for ( uint32_t corner : mesh.triangles )
		if ( corner < static_cast < uint32_t > ( data->count ) )
			used [ corner ] = 1;

	for ( int32_t v = 0; v < data->count && v < which.count ( ); v++ ) {

		if ( !which [ static_cast < size_t > ( v ) ] || !used [ static_cast < size_t > ( v ) ] )
			continue;

		const float* g = geometric.data ( ) + static_cast < size_t > ( v ) * 3;

		if ( g [ 0 ] * g [ 0 ] + g [ 1 ] * g [ 1 ] + g [ 2 ] * g [ 2 ] < 0.5f )
			continue;

		uint8_t* vertex = data->bytes.data ( ) + static_cast < size_t > ( v ) * data->stride;
		float normal [ 3 ] = { };
		float tangent [ 3 ] = { };
		float sign = 1.0f;

		if ( !decode_vertex_normal ( vertex, data->normal_offset, data->normal_format, normal, tangent, sign ) )
			continue;

		float along = tangent [ 0 ] * g [ 0 ] + tangent [ 1 ] * g [ 1 ] + tangent [ 2 ] * g [ 2 ];
		float fresh [ 3 ] = { tangent [ 0 ] - g [ 0 ] * along, tangent [ 1 ] - g [ 1 ] * along, tangent [ 2 ] - g [ 2 ] * along };
		float length = math::sqrt ( fresh [ 0 ] * fresh [ 0 ] + fresh [ 1 ] * fresh [ 1 ] + fresh [ 2 ] * fresh [ 2 ] );

		if ( length < 1e-4f ) {

			float second [ 3 ] = { };

			tangent_basis ( g, fresh, second );

		} else
			for ( int32_t k = 0; k < 3; k++ )
				fresh [ k ] /= length;

		if ( encode_vertex_normal ( vertex, data->normal_offset, data->normal_format, g, fresh, sign ) )
			written++;

	}

	if ( written )
		store_mesh_vertices ( doc, *data );

	return written;

}