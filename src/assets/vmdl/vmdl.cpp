#include "assets/vmdl/vmdl.h"
#include "assets/model/model.h"
#include "assets/source2/source2.h"
#include "assets/meshopt/meshopt.h"
#include "base/zstd/zstd.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool assets::resource_block_at ( const uint8_t* data, uint64_t size, int32_t index, uint64_t& offset, uint64_t& length ) {

	if ( size < 16 || index < 0 )
		return false;

	uint64_t table = 8 + static_cast < uint64_t > ( read_u32 ( data + 8 ) );
	uint32_t count = read_u32 ( data + 12 );
	uint64_t at = table + static_cast < uint64_t > ( index ) * 12;

	if ( static_cast < uint32_t > ( index ) >= count || at + 12 > size )
		return false;

	offset = at + 4 + read_u32 ( data + at + 4 );
	length = read_u32 ( data + at + 8 );

	return offset + length <= size;

}

float assets::half_to_float ( uint32_t bits ) {

	uint32_t sign = ( bits >> 15 ) & 1;
	uint32_t exponent = ( bits >> 10 ) & 31;
	uint32_t mantissa = bits & 1023;
	float value = 0.0f;

	if ( exponent == 0 )
		value = static_cast < float > ( mantissa ) / 1024.0f / 16384.0f;
	else if ( exponent == 31 )
		value = 65504.0f;
	else {

		float scale = 1.0f;
		int32_t power = static_cast < int32_t > ( exponent ) - 15;

		for ( int32_t i = 0; i < ( power < 0 ? -power : power ); i++ )
			scale = power < 0 ? scale * 0.5f : scale * 2.0f;

		value = ( 1.0f + static_cast < float > ( mantissa ) / 1024.0f ) * scale;

	}

	return sign ? -value : value;

}

bool assets::read_field ( const uint8_t* vertex, const vertex_field& field, int32_t components, float* out ) {

	if ( field.offset < 0 )
		return false;

	const uint8_t* at = vertex + field.offset;

	for ( int32_t k = 0; k < components; k++ ) {

		if ( field.format == format_float3 || field.format == format_float4 || field.format == format_float2 ) {

			uint32_t bits = read_u32 ( at + k * 4 );

			for ( int32_t b = 0; b < 4; b++ )
				reinterpret_cast < uint8_t* > ( &out [ k ] ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

		} else if ( field.format == format_half2 )
			out [ k ] = half_to_float ( read_u16 ( at + k * 2 ) );
		else if ( field.format == format_unorm16x2 )
			out [ k ] = static_cast < float > ( read_u16 ( at + k * 2 ) ) / 65535.0f;
		else if ( field.format == format_snorm16x2 ) {

			int32_t value = static_cast < int16_t > ( read_u16 ( at + k * 2 ) );

			out [ k ] = static_cast < float > ( value < -32767 ? -32767 : value ) / 32767.0f;

		} else
			return false;

	}

	return true;

}

bool assets::load_buffer ( const uint8_t* data, uint64_t size, const kv3_document& control, int32_t buffer, bool indices, base::list < uint8_t >& vertex_bytes, base::list < uint32_t >& index_values, int32_t& count, int32_t& stride ) {

	int32_t block = static_cast < int32_t > ( kv3_integer ( control, buffer, L"m_nBlockIndex", -1 ) );
	bool meshopt = kv3_integer ( control, buffer, L"m_bMeshoptCompressed", 0 ) != 0;
	bool zstd = kv3_integer ( control, buffer, L"m_bCompressedZSTD", 0 ) != 0;
	uint64_t offset = 0;
	uint64_t length = 0;

	count = static_cast < int32_t > ( kv3_integer ( control, buffer, L"m_nElementCount", 0 ) );
	stride = static_cast < int32_t > ( kv3_integer ( control, buffer, L"m_nElementSizeInBytes", 0 ) );

	if ( count <= 0 || stride <= 0 || !resource_block_at ( data, size, block, offset, length ) )
		return false;

	const uint8_t* bytes = data + offset;
	base::list < uint8_t > unpacked;

	if ( zstd ) {

		uint64_t limit = static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( stride ) * 2 + 4096;

		if ( !base::zstd_decompress ( bytes, length, unpacked, limit ) )
			return false;

		bytes = unpacked.data ( );
		length = static_cast < uint64_t > ( unpacked.count ( ) );

	}

	if ( indices ) {

		if ( meshopt )
			return decode_indices ( bytes, length, count, index_values );

		if ( static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( stride ) > length )
			return false;

		index_values.clear ( );

		for ( int32_t i = 0; i < count; i++ )
			index_values.push ( stride == 2 ? read_u16 ( bytes + i * 2 ) : read_u32 ( bytes + i * 4 ) );

		return true;

	}

	if ( meshopt )
		return decode_vertices ( bytes, length, count, stride, vertex_bytes );

	if ( static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( stride ) > length )
		return false;

	vertex_bytes.clear ( );

	for ( uint64_t i = 0; i < static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( stride ); i++ )
		vertex_bytes.push ( bytes [ i ] );

	return true;

}

void assets::smooth_normals ( model_mesh& mesh ) {

	for ( model_vertex& vertex : mesh.vertices ) {

		vertex.normal [ 0 ] = 0.0f;
		vertex.normal [ 1 ] = 0.0f;
		vertex.normal [ 2 ] = 0.0f;

	}

	int32_t total = mesh.vertices.count ( );

	for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 ) {

		uint32_t a = mesh.indices [ static_cast < size_t > ( i ) ];
		uint32_t b = mesh.indices [ static_cast < size_t > ( i + 1 ) ];
		uint32_t c = mesh.indices [ static_cast < size_t > ( i + 2 ) ];

		if ( a >= static_cast < uint32_t > ( total ) || b >= static_cast < uint32_t > ( total ) || c >= static_cast < uint32_t > ( total ) )
			continue;

		const float* pa = mesh.vertices [ a ].position;
		const float* pb = mesh.vertices [ b ].position;
		const float* pc = mesh.vertices [ c ].position;
		float ab [ 3 ] = { pb [ 0 ] - pa [ 0 ], pb [ 1 ] - pa [ 1 ], pb [ 2 ] - pa [ 2 ] };
		float ac [ 3 ] = { pc [ 0 ] - pa [ 0 ], pc [ 1 ] - pa [ 1 ], pc [ 2 ] - pa [ 2 ] };
		float n [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };
		uint32_t corners [ 3 ] = { a, b, c };

		for ( uint32_t corner : corners ) {

			for ( int32_t k = 0; k < 3; k++ )
				mesh.vertices [ corner ].normal [ k ] += n [ k ];

		}

	}

	for ( model_vertex& vertex : mesh.vertices ) {

		float length = math::sqrt ( vertex.normal [ 0 ] * vertex.normal [ 0 ] + vertex.normal [ 1 ] * vertex.normal [ 1 ] + vertex.normal [ 2 ] * vertex.normal [ 2 ] );

		if ( length > 0.0f ) {

			for ( int32_t k = 0; k < 3; k++ )
				vertex.normal [ k ] /= length;

		} else
			vertex.normal [ 1 ] = 1.0f;

	}

}

bool assets::load_vmdl ( const uint8_t* data, uint64_t size, model_mesh& out, base::text& problem ) {

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document control;

	out = model_mesh ( );

	if ( !find_resource_block ( data, size, "CTRL", offset, length ) || !parse_kv3 ( data + offset, length, control ) ) {

		problem.set ( L"This model has no embedded mesh this viewer can read." );

		return false;

	}

	int32_t meshes = kv3_child ( control, 0, L"embedded_meshes" );
	int32_t chosen = kv3_element ( control, meshes, 0 );

	for ( int32_t i = 0; meshes >= 0 && i < control.nodes [ static_cast < size_t > ( meshes ) ].count; i++ ) {

		int32_t candidate = kv3_element ( control, meshes, i );

		if ( base::contains_folded ( kv3_string ( control, candidate, L"m_Name" ), L"hd" ) )
			chosen = candidate;

	}

	if ( chosen < 0 ) {

		problem.set ( L"The model lists no meshes." );

		return false;

	}

	out.name.set ( kv3_string ( control, chosen, L"m_Name" ) );

	int32_t vertex_buffer = kv3_element ( control, kv3_child ( control, chosen, L"m_vertexBuffers" ), 0 );
	int32_t index_buffer = kv3_element ( control, kv3_child ( control, chosen, L"m_indexBuffers" ), 0 );
	int32_t fields = kv3_child ( control, vertex_buffer, L"m_inputLayoutFields" );
	vertex_field position;
	vertex_field texcoord;

	for ( int32_t i = 0; fields >= 0 && i < control.nodes [ static_cast < size_t > ( fields ) ].count; i++ ) {

		int32_t field = kv3_element ( control, fields, i );
		const wchar_t* semantic = kv3_string ( control, field, L"m_pSemanticName" );
		int64_t semantic_index = kv3_integer ( control, field, L"m_nSemanticIndex", 0 );
		vertex_field made;

		made.format = static_cast < int32_t > ( kv3_integer ( control, field, L"m_Format", 0 ) );
		made.offset = static_cast < int32_t > ( kv3_integer ( control, field, L"m_nOffset", -1 ) );

		if ( base::same_text ( semantic, L"POSITION" ) && semantic_index == 0 )
			position = made;
		else if ( base::same_text ( semantic, L"TEXCOORD" ) && semantic_index == 0 )
			texcoord = made;

	}

	base::list < uint8_t > vertex_bytes;
	base::list < uint32_t > raw_indices;
	base::list < uint8_t > unused_bytes;
	base::list < uint32_t > unused_indices;
	int32_t vertex_count = 0;
	int32_t stride = 0;
	int32_t index_count = 0;
	int32_t index_stride = 0;

	if ( !load_buffer ( data, size, control, vertex_buffer, false, vertex_bytes, unused_indices, vertex_count, stride ) || !load_buffer ( data, size, control, index_buffer, true, unused_bytes, raw_indices, index_count, index_stride ) ) {

		problem.set ( L"The model's vertex or index data did not decode." );

		return false;

	}

	if ( position.offset < 0 || ( position.format != format_float3 && position.format != format_float4 ) ) {

		problem.set ( L"The model's positions are in a format this viewer does not read." );

		return false;

	}

	out.vertices.resize ( static_cast < size_t > ( vertex_count ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		out.low [ i ] = 1e30f;
		out.high [ i ] = -1e30f;

	}

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		const uint8_t* vertex = vertex_bytes.data ( ) + static_cast < size_t > ( v ) * stride;
		float source [ 3 ] = { };
		model_vertex& made = out.vertices [ static_cast < size_t > ( v ) ];

		read_field ( vertex, position, 3, source );
		made.position [ 0 ] = source [ 0 ];
		made.position [ 1 ] = source [ 2 ];
		made.position [ 2 ] = -source [ 1 ];

		if ( texcoord.offset >= 0 )
			read_field ( vertex, texcoord, 2, made.uv );

		for ( int32_t k = 0; k < 3; k++ ) {

			out.low [ k ] = made.position [ k ] < out.low [ k ] ? made.position [ k ] : out.low [ k ];
			out.high [ k ] = made.position [ k ] > out.high [ k ] ? made.position [ k ] : out.high [ k ];

		}

	}

	kv3_document mesh_data;
	int32_t data_block = static_cast < int32_t > ( kv3_integer ( control, chosen, L"m_nDataBlock", -1 ) );
	bool have_calls = resource_block_at ( data, size, data_block, offset, length ) && parse_kv3 ( data + offset, length, mesh_data );
	int32_t calls = have_calls ? kv3_child ( mesh_data, kv3_element ( mesh_data, kv3_child ( mesh_data, 0, L"m_sceneObjects" ), 0 ), L"m_drawCalls" ) : -1;

	for ( int32_t c = 0; calls >= 0 && c < mesh_data.nodes [ static_cast < size_t > ( calls ) ].count; c++ ) {

		int32_t call = kv3_element ( mesh_data, calls, c );
		int64_t start = kv3_integer ( mesh_data, call, L"m_nStartIndex", 0 );
		int64_t count = kv3_integer ( mesh_data, call, L"m_nIndexCount", 0 );
		int64_t base_vertex = kv3_integer ( mesh_data, call, L"m_nBaseVertex", 0 );
		model_part& part = out.parts.emplace ( );

		part.first_index = static_cast < uint32_t > ( out.indices.count ( ) );
		part.material.set ( kv3_string ( mesh_data, call, L"m_material" ) );

		for ( int64_t i = start; i < start + count && i < raw_indices.count ( ); i++ ) {

			uint32_t index = raw_indices [ static_cast < size_t > ( i ) ] + static_cast < uint32_t > ( base_vertex );

			out.indices.push ( index < static_cast < uint32_t > ( vertex_count ) ? index : 0 );

		}

		part.index_count = static_cast < uint32_t > ( out.indices.count ( ) ) - part.first_index;

	}

	if ( out.parts.empty ( ) ) {

		model_part& part = out.parts.emplace ( );

		for ( uint32_t index : raw_indices )
			out.indices.push ( index < static_cast < uint32_t > ( vertex_count ) ? index : 0 );

		part.index_count = static_cast < uint32_t > ( out.indices.count ( ) );

	}

	smooth_normals ( out );

	return !out.indices.empty ( );

}

bool assets::material_texture ( const uint8_t* data, uint64_t size, base::text& texture ) {

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document material;

	texture.set ( L"" );

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || !parse_kv3 ( data + offset, length, material ) )
		return false;

	int32_t params = kv3_child ( material, 0, L"m_textureParams" );
	const wchar_t* shader = kv3_string ( material, 0, L"m_shaderName" );
	bool custom = shader && base::contains_folded ( shader, L"customweapon" );
	const wchar_t* color = nullptr;
	const wchar_t* pattern = nullptr;

	for ( int32_t i = 0; params >= 0 && i < material.nodes [ static_cast < size_t > ( params ) ].count; i++ ) {

		int32_t item = kv3_element ( material, params, i );
		const wchar_t* name = kv3_string ( material, item, L"m_name" );
		const wchar_t* value = kv3_string ( material, item, L"m_pValue" );

		if ( !name || !value )
			continue;

		if ( base::same_text ( name, L"g_tColor" ) || base::same_text ( name, L"g_tColor1" ) )
			color = color ? color : value;
		else if ( base::same_text ( name, L"g_tPattern" ) )
			pattern = value;

	}

	const wchar_t* chosen = custom && pattern ? pattern : color;

	if ( !chosen )
		return false;

	texture.set ( base::writer ( ).add ( chosen ).add ( L"_c" ).text ( ) );

	return true;

}