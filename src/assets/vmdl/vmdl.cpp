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

		} else if ( field.format == format_rgba8_unorm )
			out [ k ] = static_cast < float > ( at [ k ] ) / 255.0f;
		else if ( field.format == format_rgba8_uint )
			out [ k ] = static_cast < float > ( at [ k ] );
		else if ( field.format == format_rgba16_uint )
			out [ k ] = static_cast < float > ( read_u16 ( at + k * 2 ) );
		else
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

	vertex_bytes.resize_raw ( static_cast < size_t > ( count ) * static_cast < size_t > ( stride ) );

	for ( uint64_t i = 0; i < static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( stride ); i++ )
		vertex_bytes [ static_cast < size_t > ( i ) ] = bytes [ i ];

	return true;

}

void assets::set_vertex_field ( mesh_buffer& buffer, const wchar_t* semantic, int64_t index, const vertex_field& field ) {

	if ( index != 0 )
		return;

	if ( !base::compare_folded ( semantic, L"POSITION" ) )
		buffer.position = field;
	else if ( !base::compare_folded ( semantic, L"TEXCOORD" ) )
		buffer.texcoord = field;
	else if ( !base::compare_folded ( semantic, L"BLENDINDICES" ) )
		buffer.blend_indices = field;
	else if ( !base::compare_folded ( semantic, L"BLENDWEIGHT" ) )
		buffer.blend_weights = field;

}

bool assets::read_vbib ( const uint8_t* data, uint64_t size, int32_t block, base::list < mesh_buffer >& vertices, base::list < mesh_buffer >& indices ) {

	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !resource_block_at ( data, size, block, offset, length ) || length < 16 )
		return false;

	const uint8_t* start = data + offset;

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		uint64_t table = static_cast < uint64_t > ( kind * 8 ) + read_u32 ( start + kind * 8 );
		uint32_t count = read_u32 ( start + kind * 8 + 4 );

		for ( uint32_t b = 0; b < count && b < 256; b++ ) {

			uint64_t at = table + static_cast < uint64_t > ( b ) * vbib_buffer_bytes;

			if ( at + vbib_buffer_bytes > length )
				return false;

			mesh_buffer& buffer = kind == 0 ? vertices.emplace ( ) : indices.emplace ( );
			uint32_t raw_size = read_u32 ( start + at + 4 );
			uint64_t attributes = at + 8 + read_u32 ( start + at + 8 );
			uint32_t attribute_count = read_u32 ( start + at + 12 );
			uint64_t payload = at + 16 + read_u32 ( start + at + 16 );
			uint32_t payload_size = read_u32 ( start + at + 20 );

			buffer.count = static_cast < int32_t > ( read_u32 ( start + at ) );
			buffer.stride = static_cast < int32_t > ( raw_size & vbib_size_mask );

			for ( uint32_t a = 0; kind == 0 && a < attribute_count && attributes + static_cast < uint64_t > ( a + 1 ) * vbib_attribute_bytes <= length; a++ ) {

				const uint8_t* attribute = start + attributes + static_cast < uint64_t > ( a ) * vbib_attribute_bytes;
				wchar_t semantic [ vbib_semantic_bytes + 1 ] = { };
				vertex_field field;

				for ( uint32_t k = 0; k < vbib_semantic_bytes && attribute [ k ]; k++ )
					semantic [ k ] = static_cast < wchar_t > ( attribute [ k ] );

				field.format = static_cast < int32_t > ( read_u32 ( attribute + vbib_semantic_bytes + 4 ) );
				field.offset = static_cast < int32_t > ( read_u32 ( attribute + vbib_semantic_bytes + 8 ) );
				set_vertex_field ( buffer, semantic, static_cast < int32_t > ( read_u32 ( attribute + vbib_semantic_bytes ) ), field );

			}

			if ( buffer.count <= 0 || buffer.stride <= 0 || payload + payload_size > length )
				continue;

			const uint8_t* bytes = start + payload;
			uint64_t available = payload_size;
			base::list < uint8_t > unpacked;
			uint64_t plain = static_cast < uint64_t > ( buffer.count ) * static_cast < uint64_t > ( buffer.stride );

			if ( raw_size & vbib_zstd_flag ) {

				if ( !base::zstd_decompress ( bytes, available, unpacked, plain * 2 + 4096 ) )
					continue;

				bytes = unpacked.data ( );
				available = static_cast < uint64_t > ( unpacked.count ( ) );

			}

			if ( available == plain ) {

				if ( kind == 0 ) {

					buffer.bytes.resize_raw ( static_cast < size_t > ( plain ) );

					for ( uint64_t i = 0; i < plain; i++ )
						buffer.bytes [ static_cast < size_t > ( i ) ] = bytes [ i ];

				} else
					for ( int32_t i = 0; i < buffer.count; i++ )
						buffer.values.push ( buffer.stride == 2 ? read_u16 ( bytes + i * 2 ) : read_u32 ( bytes + i * 4 ) );

				buffer.loaded = true;

			} else
				buffer.loaded = kind == 0 ? decode_vertices ( bytes, available, buffer.count, buffer.stride, buffer.bytes ) : decode_indices ( bytes, available, buffer.count, buffer.values );

		}

	}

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

void assets::quaternion_matrix ( const float* rotation, const float* position, float* matrix ) {

	float x = rotation [ 0 ];
	float y = rotation [ 1 ];
	float z = rotation [ 2 ];
	float w = rotation [ 3 ];

	matrix [ 0 ] = 1.0f - 2.0f * ( y * y + z * z );
	matrix [ 1 ] = 2.0f * ( x * y + z * w );
	matrix [ 2 ] = 2.0f * ( x * z - y * w );
	matrix [ 3 ] = 0.0f;
	matrix [ 4 ] = 2.0f * ( x * y - z * w );
	matrix [ 5 ] = 1.0f - 2.0f * ( x * x + z * z );
	matrix [ 6 ] = 2.0f * ( y * z + x * w );
	matrix [ 7 ] = 0.0f;
	matrix [ 8 ] = 2.0f * ( x * z + y * w );
	matrix [ 9 ] = 2.0f * ( y * z - x * w );
	matrix [ 10 ] = 1.0f - 2.0f * ( x * x + y * y );
	matrix [ 11 ] = 0.0f;
	matrix [ 12 ] = position [ 0 ];
	matrix [ 13 ] = position [ 1 ];
	matrix [ 14 ] = position [ 2 ];
	matrix [ 15 ] = 1.0f;

}

void assets::build_bone_matrices ( model_mesh& out ) {

	for ( int32_t i = 0; i < out.bones.count ( ); i++ ) {

		model_bone& bone = out.bones [ static_cast < size_t > ( i ) ];
		float local [ 16 ];

		quaternion_matrix ( bone.rotation, bone.position, local );

		if ( bone.parent < 0 || bone.parent >= i ) {

			for ( int32_t k = 0; k < 16; k++ )
				bone.world [ k ] = local [ k ];

			continue;

		}

		const float* parent = out.bones [ static_cast < size_t > ( bone.parent ) ].world;

		for ( int32_t row = 0; row < 4; row++ ) {

			for ( int32_t column = 0; column < 4; column++ ) {

				float sum = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					sum += local [ row * 4 + k ] * parent [ k * 4 + column ];

				bone.world [ row * 4 + column ] = sum;

			}

		}

	}

}

void assets::read_model_data ( const kv3_document& model, model_mesh& out ) {

	int32_t groups = kv3_child ( model, 0, L"m_meshGroups" );
	int32_t materials = kv3_child ( model, 0, L"m_materialGroups" );
	int32_t skeleton = kv3_child ( model, 0, L"m_modelSkeleton" );
	int64_t defaults = kv3_integer ( model, 0, L"m_nDefaultMeshGroupMask", -1 );

	out.default_groups = static_cast < uint64_t > ( defaults );

	for ( int32_t i = 0; i < kv3_count ( model, groups ); i++ )
		out.mesh_groups.push ( base::text ( kv3_string ( model, kv3_element ( model, groups, i ), nullptr ) ) );

	for ( int32_t i = 0; i < kv3_count ( model, materials ); i++ ) {

		int32_t item = kv3_element ( model, materials, i );
		int32_t list = kv3_child ( model, item, L"m_materials" );
		material_group& made = out.material_groups.emplace ( );

		made.name.set ( kv3_string ( model, item, L"m_name" ) );

		for ( int32_t k = 0; k < kv3_count ( model, list ); k++ )
			made.materials.push ( base::text ( kv3_string ( model, kv3_element ( model, list, k ), nullptr ) ) );

	}

	int32_t names = kv3_child ( model, skeleton, L"m_boneName" );
	int32_t parents = kv3_child ( model, skeleton, L"m_nParent" );
	int32_t positions = kv3_child ( model, skeleton, L"m_bonePosParent" );
	int32_t rotations = kv3_child ( model, skeleton, L"m_boneRotParent" );

	for ( int32_t i = 0; i < kv3_count ( model, names ) && i < model_bone_limit; i++ ) {

		model_bone& bone = out.bones.emplace ( );
		int32_t position = kv3_element ( model, positions, i );
		int32_t rotation = kv3_element ( model, rotations, i );
		float source [ 3 ] = { };
		float quaternion [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		bone.name.set ( kv3_string ( model, kv3_element ( model, names, i ), nullptr ) );
		bone.parent = static_cast < int32_t > ( kv3_integer ( model, kv3_element ( model, parents, i ), nullptr, -1 ) );

		for ( int32_t k = 0; k < 3; k++ )
			source [ k ] = static_cast < float > ( kv3_real ( model, kv3_element ( model, position, k ), nullptr, 0.0 ) );

		for ( int32_t k = 0; k < 4; k++ )
			quaternion [ k ] = static_cast < float > ( kv3_real ( model, kv3_element ( model, rotation, k ), nullptr, k == 3 ? 1.0 : 0.0 ) );

		bone.position [ 0 ] = source [ 0 ];
		bone.position [ 1 ] = source [ 2 ];
		bone.position [ 2 ] = -source [ 1 ];
		bone.rotation [ 0 ] = quaternion [ 0 ];
		bone.rotation [ 1 ] = quaternion [ 2 ];
		bone.rotation [ 2 ] = -quaternion [ 1 ];
		bone.rotation [ 3 ] = quaternion [ 3 ];

	}

	build_bone_matrices ( out );

}

bool assets::load_embedded_mesh ( const uint8_t* data, uint64_t size, const kv3_document& control, int32_t embedded, const kv3_document& model, model_mesh& out ) {

	int32_t mesh_index = static_cast < int32_t > ( kv3_integer ( control, embedded, L"m_nMeshIndex", kv3_integer ( control, embedded, L"mesh_index", 0 ) ) );
	int32_t vertex_list = kv3_child ( control, embedded, L"m_vertexBuffers" );
	int32_t index_list = kv3_child ( control, embedded, L"m_indexBuffers" );
	int32_t vbib_block = static_cast < int32_t > ( kv3_integer ( control, embedded, L"vbib_block", -1 ) );
	int32_t group_masks = kv3_child ( model, 0, L"m_refMeshGroupMasks" );
	int32_t lod_masks = kv3_child ( model, 0, L"m_refLODGroupMasks" );
	int32_t remap = kv3_child ( model, 0, L"m_remappingTable" );
	int32_t remap_starts = kv3_child ( model, 0, L"m_remappingTableStarts" );
	int32_t remap_start = static_cast < int32_t > ( kv3_integer ( model, kv3_element ( model, remap_starts, mesh_index ), nullptr, -1 ) );
	uint64_t group_mask = static_cast < uint64_t > ( kv3_integer ( model, kv3_element ( model, group_masks, mesh_index ), nullptr, -1 ) );
	uint32_t lod_mask = static_cast < uint32_t > ( kv3_integer ( model, kv3_element ( model, lod_masks, mesh_index ), nullptr, 1 ) );
	base::list < int32_t > offsets;
	base::list < base::list < uint32_t > > index_buffers;

	base::list < mesh_buffer > vertex_buffers;
	base::list < mesh_buffer > index_sources;
	const wchar_t* mesh_name = kv3_string ( control, embedded, L"m_Name" );

	out.mesh_names.push ( base::text ( mesh_name && *mesh_name ? mesh_name : kv3_string ( control, embedded, L"name" ) ) );

	if ( vertex_list < 0 && vbib_block >= 0 )
		read_vbib ( data, size, vbib_block, vertex_buffers, index_sources );

	for ( int32_t k = 0; k < kv3_count ( control, vertex_list ); k++ ) {

		int32_t buffer = kv3_element ( control, vertex_list, k );
		int32_t fields = kv3_child ( control, buffer, L"m_inputLayoutFields" );
		mesh_buffer& made_buffer = vertex_buffers.emplace ( );
		base::list < uint32_t > unused;

		for ( int32_t f = 0; f < kv3_count ( control, fields ); f++ ) {

			int32_t field = kv3_element ( control, fields, f );
			vertex_field made;

			made.format = static_cast < int32_t > ( kv3_integer ( control, field, L"m_Format", 0 ) );
			made.offset = static_cast < int32_t > ( kv3_integer ( control, field, L"m_nOffset", -1 ) );
			set_vertex_field ( made_buffer, kv3_string ( control, field, L"m_pSemanticName" ), kv3_integer ( control, field, L"m_nSemanticIndex", 0 ), made );

		}

		made_buffer.loaded = load_buffer ( data, size, control, buffer, false, made_buffer.bytes, unused, made_buffer.count, made_buffer.stride );

	}

	for ( int32_t k = 0; k < kv3_count ( control, index_list ); k++ ) {

		mesh_buffer& made_buffer = index_sources.emplace ( );
		base::list < uint8_t > unused;

		made_buffer.loaded = load_buffer ( data, size, control, kv3_element ( control, index_list, k ), true, unused, made_buffer.values, made_buffer.count, made_buffer.stride );

	}

	for ( const mesh_buffer& source_buffer : index_sources )
		index_buffers.push ( source_buffer.values );

	for ( const mesh_buffer& source_buffer : vertex_buffers ) {

		const base::list < uint8_t >& bytes = source_buffer.bytes;
		const vertex_field& position = source_buffer.position;
		const vertex_field& texcoord = source_buffer.texcoord;
		const vertex_field& blend_indices = source_buffer.blend_indices;
		const vertex_field& blend_weights = source_buffer.blend_weights;
		int32_t count = source_buffer.count;
		int32_t stride = source_buffer.stride;

		offsets.push ( out.vertices.count ( ) );

		if ( !source_buffer.loaded || position.offset < 0 || ( position.format != format_float3 && position.format != format_float4 ) || bytes.count ( ) < count * stride )
			continue;

		size_t start = static_cast < size_t > ( out.vertices.count ( ) );

		out.vertices.resize ( start + static_cast < size_t > ( count ) );

		for ( int32_t v = 0; v < count; v++ ) {

			const uint8_t* vertex = bytes.data ( ) + static_cast < size_t > ( v ) * stride;
			model_vertex& made = out.vertices [ start + static_cast < size_t > ( v ) ];
			float source [ 4 ] = { };

			read_field ( vertex, position, 3, source );
			made.position [ 0 ] = source [ 0 ];
			made.position [ 1 ] = source [ 2 ];
			made.position [ 2 ] = -source [ 1 ];

			if ( texcoord.offset >= 0 )
				read_field ( vertex, texcoord, 2, made.uv );

			if ( blend_indices.offset >= 0 && read_field ( vertex, blend_indices, 4, source ) ) {

				float weights [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };

				if ( blend_weights.offset >= 0 )
					read_field ( vertex, blend_weights, 4, weights );

				for ( int32_t b = 0; b < 4; b++ ) {

					int32_t local = static_cast < int32_t > ( source [ b ] );
					int32_t global = remap_start >= 0 ? static_cast < int32_t > ( kv3_integer ( model, kv3_element ( model, remap, remap_start + local ), nullptr, local ) ) : local;

					made.bones [ b ] = static_cast < uint16_t > ( global < 0 ? 0 : global );
					made.weights [ b ] = weights [ b ];

				}

				out.skinned = true;

			} else
				made.weights [ 0 ] = 1.0f;

		}

	}

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document mesh_data;
	int32_t data_block = static_cast < int32_t > ( kv3_integer ( control, embedded, L"m_nDataBlock", kv3_integer ( control, embedded, L"data_block", -1 ) ) );

	if ( !resource_block_at ( data, size, data_block, offset, length ) || !parse_kv3 ( data + offset, length, mesh_data ) )
		return false;

	int32_t objects = kv3_child ( mesh_data, 0, L"m_sceneObjects" );
	bool any = false;

	for ( int32_t o = 0; o < kv3_count ( mesh_data, objects ); o++ ) {

		int32_t calls = kv3_child ( mesh_data, kv3_element ( mesh_data, objects, o ), L"m_drawCalls" );

		for ( int32_t c = 0; c < kv3_count ( mesh_data, calls ); c++ ) {

			int32_t call = kv3_element ( mesh_data, calls, c );
			int64_t start = kv3_integer ( mesh_data, call, L"m_nStartIndex", 0 );
			int64_t count = kv3_integer ( mesh_data, call, L"m_nIndexCount", 0 );
			int64_t base_vertex = kv3_integer ( mesh_data, call, L"m_nBaseVertex", 0 );
			int32_t vertex_slot = static_cast < int32_t > ( kv3_integer ( mesh_data, kv3_element ( mesh_data, kv3_child ( mesh_data, call, L"m_vertexBuffers" ), 0 ), L"m_hBuffer", 0 ) );
			int32_t index_slot = static_cast < int32_t > ( kv3_integer ( mesh_data, kv3_child ( mesh_data, call, L"m_indexBuffer" ), L"m_hBuffer", 0 ) );

			if ( vertex_slot < 0 || vertex_slot >= offsets.count ( ) || index_slot < 0 || index_slot >= index_buffers.count ( ) )
				continue;

			const base::list < uint32_t >& source = index_buffers [ static_cast < size_t > ( index_slot ) ];
			uint32_t vertex_offset = static_cast < uint32_t > ( offsets [ static_cast < size_t > ( vertex_slot ) ] );
			uint32_t limit = static_cast < uint32_t > ( out.vertices.count ( ) );
			model_part& part = out.parts.emplace ( );

			part.first_index = static_cast < uint32_t > ( out.indices.count ( ) );
			part.material.set ( kv3_string ( mesh_data, call, L"m_material" ) );
			part.mesh = mesh_index;
			part.lod_mask = lod_mask ? lod_mask : 1;
			part.group_mask = group_mask;

			for ( int64_t i = start; i < start + count && i < source.count ( ); i++ ) {

				uint32_t index = source [ static_cast < size_t > ( i ) ] + static_cast < uint32_t > ( base_vertex ) + vertex_offset;

				out.indices.push ( index < limit ? index : vertex_offset );

			}

			part.index_count = static_cast < uint32_t > ( out.indices.count ( ) ) - part.first_index;
			any = true;

		}

	}

	return any;

}

void assets::model_bounds ( model_mesh& out, uint32_t lod_mask, uint64_t group_mask ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out.low [ i ] = 1e30f;
		out.high [ i ] = -1e30f;

	}

	for ( const model_part& part : out.parts ) {

		if ( !( part.lod_mask & lod_mask ) || !( part.group_mask & group_mask ) )
			continue;

		for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && i < static_cast < uint32_t > ( out.indices.count ( ) ); i++ ) {

			const float* p = out.vertices [ out.indices [ i ] ].position;

			for ( int32_t k = 0; k < 3; k++ ) {

				out.low [ k ] = p [ k ] < out.low [ k ] ? p [ k ] : out.low [ k ];
				out.high [ k ] = p [ k ] > out.high [ k ] ? p [ k ] : out.high [ k ];

			}

		}

	}

	if ( out.low [ 0 ] > out.high [ 0 ] ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			out.low [ i ] = -1.0f;
			out.high [ i ] = 1.0f;

		}

	}

}

bool assets::load_vmdl ( const uint8_t* data, uint64_t size, model_mesh& out, base::text& problem ) {

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document control;
	kv3_document model;

	out = model_mesh ( );

	if ( find_resource_block ( data, size, "DATA", offset, length ) )
		parse_kv3 ( data + offset, length, model );

	if ( !model.nodes.empty ( ) )
		read_model_data ( model, out );

	if ( !find_resource_block ( data, size, "CTRL", offset, length ) || !parse_kv3 ( data + offset, length, control ) ) {

		problem.set ( L"This model has no embedded mesh this viewer can read." );

		return false;

	}

	int32_t meshes = kv3_child ( control, 0, L"embedded_meshes" );

	for ( int32_t i = 0; i < kv3_count ( control, meshes ); i++ )
		load_embedded_mesh ( data, size, control, kv3_element ( control, meshes, i ), model, out );

	if ( out.parts.empty ( ) || out.indices.empty ( ) ) {

		problem.set ( L"The model's meshes did not decode." );

		return false;

	}

	uint32_t lods = 0;

	for ( const model_part& part : out.parts )
		lods |= part.lod_mask;

	out.lod_count = 1;

	while ( out.lod_count < 32 && ( lods >> out.lod_count ) )
		out.lod_count++;

	out.name.set ( out.mesh_names.empty ( ) ? L"" : out.mesh_names [ 0 ].get ( ) );
	smooth_normals ( out );
	model_bounds ( out, 1, out.default_groups );

	return true;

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

	for ( int32_t pass = 0; pass < 3 && !chosen; pass++ ) {

		const wchar_t* wanted [ 3 ] = { L"albedo", L"color", L"" };

		for ( const base::text& value : material.strings ) {

			const wchar_t* path = value.get ( );
			bool other_map = base::contains_folded ( path, L"rough" ) || base::contains_folded ( path, L"normal" ) || base::contains_folded ( path, L"mask" ) || base::contains_folded ( path, L"metal" ) || base::contains_folded ( path, L"_ao" );

			if ( !chosen && !other_map && base::ends_with_folded ( path, L".vtex" ) && ( !*wanted [ pass ] || base::contains_folded ( path, wanted [ pass ] ) ) )
				chosen = path;

		}

	}

	if ( !chosen )
		return false;

	texture.set ( base::writer ( ).add ( chosen ).add ( L"_c" ).text ( ) );

	return true;

}