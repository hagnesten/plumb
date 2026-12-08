#include "assets/mesh_edit/mesh_edit.h"
#include "assets/meshopt/meshopt.h"
#include "assets/meshopt_encode/meshopt_encode.h"
#include "base/zstd/zstd.h"
#include "base/math/math.h"
#include "assets/exr/exr.h"
#include "base/strings/strings.h"

int32_t assets::control_block ( const editable_doc& doc ) {

	return editable_doc_block ( doc, "CTRL" );

}

int32_t assets::embedded_mesh_count ( const editable_doc& doc ) {

	int32_t block = control_block ( doc );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return 0;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t meshes = tree_child ( tree, tree.root, L"embedded_meshes" );

	return meshes >= 0 ? tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ) : 0;

}

bool assets::read_mesh_vertices ( const editable_doc& doc, int32_t mesh, base::list < mesh_vertex_data >& out ) {

	out.clear ( );

	int32_t block = control_block ( doc );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t meshes = tree_child ( tree, tree.root, L"embedded_meshes" );

	if ( meshes < 0 || mesh < 0 || mesh >= tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return false;

	int32_t embedded = tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( mesh ) ];
	int32_t buffers = tree_child ( tree, embedded, L"m_vertexBuffers" );

	if ( buffers < 0 ) {

		int32_t vbib = static_cast < int32_t > ( tree_number ( tree, embedded, L"vbib_block", -1.0 ) );

		return vbib >= 0 && read_vbib_vertices ( doc, mesh, vbib, out );

	}

	for ( int32_t b = 0; b < tree.items [ static_cast < size_t > ( buffers ) ].children.count ( ); b++ ) {

		int32_t node = tree.items [ static_cast < size_t > ( buffers ) ].children [ static_cast < size_t > ( b ) ];
		mesh_vertex_data& made = out.emplace ( );
		int32_t fields = tree_child ( tree, node, L"m_inputLayoutFields" );

		made.mesh = mesh;
		made.buffer = b;
		made.node = node;
		made.block = static_cast < int32_t > ( tree_number ( tree, node, L"m_nBlockIndex", -1.0 ) );
		made.count = static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementCount", 0.0 ) );
		made.stride = static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementSizeInBytes", 0.0 ) );

		for ( int32_t f = 0; fields >= 0 && f < tree.items [ static_cast < size_t > ( fields ) ].children.count ( ); f++ ) {

			int32_t field = tree.items [ static_cast < size_t > ( fields ) ].children [ static_cast < size_t > ( f ) ];
			note_vertex_field ( made, tree_string ( tree, field, L"m_pSemanticName" ), static_cast < int64_t > ( tree_number ( tree, field, L"m_nSemanticIndex", 0.0 ) ), static_cast < int32_t > ( tree_number ( tree, field, L"m_Format", 0.0 ) ), static_cast < int32_t > ( tree_number ( tree, field, L"m_nOffset", -1.0 ) ) );

		}

		if ( made.block < 0 || made.block >= doc.blocks.count ( ) || made.count <= 0 || made.stride <= 0 )
			return false;

		const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( made.block ) ].raw;
		const uint8_t* bytes = raw.data ( );
		uint64_t length = static_cast < uint64_t > ( raw.count ( ) );
		base::list < uint8_t > unpacked;
		uint64_t total = static_cast < uint64_t > ( made.count ) * static_cast < uint64_t > ( made.stride );

		if ( tree_number ( tree, node, L"m_bCompressedZSTD", 0.0 ) > 0.5 ) {

			if ( !base::zstd_decompress ( bytes, length, unpacked, total * 2 + 4096 ) )
				return false;

			bytes = unpacked.data ( );
			length = static_cast < uint64_t > ( unpacked.count ( ) );

		}

		if ( tree_number ( tree, node, L"m_bMeshoptCompressed", 0.0 ) > 0.5 ) {

			made.meshopt = true;
			made.version = length > 0 ? bytes [ 0 ] & 0x0F : 1;

			if ( !decode_vertices ( bytes, length, made.count, made.stride, made.bytes ) )
				return false;

		} else {

			if ( total > length )
				return false;

			made.bytes.resize_raw ( static_cast < size_t > ( total ) );

			for ( uint64_t k = 0; k < total; k++ )
				made.bytes [ static_cast < size_t > ( k ) ] = bytes [ k ];

		}

	}

	return true;

}

int32_t assets::embedded_mesh_index ( const editable_doc& doc, int32_t mesh ) {

	int32_t block = control_block ( doc );

	if ( block < 0 )
		return -1;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t meshes = tree_child ( tree, tree.root, L"embedded_meshes" );

	if ( meshes < 0 || mesh < 0 || mesh >= tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return -1;

	int32_t node = tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( mesh ) ];

	return static_cast < int32_t > ( tree_number ( tree, node, L"m_nMeshIndex", tree_number ( tree, node, L"mesh_index", 0.0 ) ) );

}

int32_t assets::ensure_remapped_bone ( editable_doc& doc, int32_t mesh_index, int32_t bone ) {

	int32_t block = editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured || bone < 0 )
		return -1;

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t table = tree_child ( tree, tree.root, L"m_remappingTable" );
	int32_t starts = tree_child ( tree, tree.root, L"m_remappingTableStarts" );

	if ( table < 0 || starts < 0 || mesh_index < 0 || mesh_index >= tree.items [ static_cast < size_t > ( starts ) ].children.count ( ) )
		return -1;

	auto value_at = [ & ] ( int32_t list, int32_t k ) {

		return tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ].integer;

	};

	int32_t table_count = tree.items [ static_cast < size_t > ( table ) ].children.count ( );
	int32_t start_count = tree.items [ static_cast < size_t > ( starts ) ].children.count ( );
	int64_t start = value_at ( starts, mesh_index );
	int64_t end = table_count;

	for ( int32_t k = 0; k < start_count; k++ ) {

		int64_t other = value_at ( starts, k );

		if ( other > start && other < end )
			end = other;

	}

	if ( start < 0 || start > table_count )
		return -1;

	for ( int64_t k = start; k < end; k++ )
		if ( value_at ( table, static_cast < int32_t > ( k ) ) == bone )
			return static_cast < int32_t > ( k - start );

	kv3_kind kind = table_count > 0 ? tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( table ) ].children [ 0 ] ) ].kind : kv3_kind::INTEGER;
	int32_t added = tree_add ( tree, table, static_cast < int32_t > ( end ), kind, nullptr );

	if ( added < 0 )
		return -1;

	tree.items [ static_cast < size_t > ( added ) ].integer = bone;

	if ( kind == kv3_kind::REAL )
		tree.items [ static_cast < size_t > ( added ) ].real = static_cast < double > ( bone );

	for ( int32_t k = 0; k < start_count; k++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( starts ) ].children [ static_cast < size_t > ( k ) ];

		if ( k != mesh_index && tree.items [ static_cast < size_t > ( item ) ].integer >= end )
			tree.items [ static_cast < size_t > ( item ) ].integer++;

	}

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	return static_cast < int32_t > ( end - start );

}

void assets::note_vertex_field ( mesh_vertex_data& data, const wchar_t* semantic, int64_t index, int32_t format, int32_t offset ) {

	if ( !semantic || index != 0 )
		return;

	if ( !base::compare_folded ( semantic, L"POSITION" ) ) {

		data.position_offset = offset;
		data.position_format = format;

	} else if ( !base::compare_folded ( semantic, L"BLENDINDICES" ) ) {

		data.index_offset = offset;
		data.index_format = format;

	} else if ( !base::compare_folded ( semantic, L"BLENDWEIGHT" ) ) {

		data.weight_offset = offset;
		data.weight_format = format;

	} else if ( !base::compare_folded ( semantic, L"NORMAL" ) ) {

		data.normal_offset = offset;
		data.normal_format = format;

	} else if ( !base::compare_folded ( semantic, L"TANGENT" ) ) {

		data.tangent_offset = offset;
		data.tangent_format = format;

	} else if ( !base::compare_folded ( semantic, L"TEXCOORD" ) ) {

		data.uv_offset = offset;
		data.uv_format = format;

	}

}

bool assets::read_blend ( const mesh_vertex_data& data, int32_t vertex, int32_t* indices, float* weights ) {

	if ( data.index_offset < 0 || vertex < 0 || vertex >= data.count )
		return false;

	const uint8_t* at = data.bytes.data ( ) + static_cast < size_t > ( vertex ) * data.stride;

	for ( int32_t k = 0; k < 4; k++ ) {

		if ( data.index_format == format_rgba8_uint )
			indices [ k ] = at [ data.index_offset + k ];
		else if ( data.index_format == format_rgba16_uint )
			indices [ k ] = at [ data.index_offset + k * 2 ] | at [ data.index_offset + k * 2 + 1 ] << 8;
		else
			return false;

		if ( data.weight_offset < 0 )
			weights [ k ] = k == 0 ? 1.0f : 0.0f;
		else if ( data.weight_format == format_rgba8_unorm )
			weights [ k ] = static_cast < float > ( at [ data.weight_offset + k ] ) / 255.0f;
		else
			return false;

	}

	return true;

}

bool assets::write_blend ( mesh_vertex_data& data, int32_t vertex, const int32_t* indices, const float* weights ) {

	int32_t checked [ 4 ] = { };
	float scratch [ 4 ] = { };

	if ( !read_blend ( data, vertex, checked, scratch ) )
		return false;

	uint8_t* at = data.bytes.data ( ) + static_cast < size_t > ( vertex ) * data.stride;

	for ( int32_t k = 0; k < 4; k++ ) {

		if ( data.index_format == format_rgba8_uint ) {

			if ( indices [ k ] < 0 || indices [ k ] > 255 )
				return false;

			at [ data.index_offset + k ] = static_cast < uint8_t > ( indices [ k ] );

		} else {

			at [ data.index_offset + k * 2 ] = static_cast < uint8_t > ( indices [ k ] );
			at [ data.index_offset + k * 2 + 1 ] = static_cast < uint8_t > ( indices [ k ] >> 8 );

		}

		if ( data.weight_offset >= 0 ) {

			float clamped = weights [ k ] < 0.0f ? 0.0f : ( weights [ k ] > 1.0f ? 1.0f : weights [ k ] );

			at [ data.weight_offset + k ] = static_cast < uint8_t > ( clamped * 255.0f + 0.5f );

		}

	}

	return true;

}

uint32_t assets::raw_u32 ( const base::list < uint8_t >& bytes, uint64_t at ) {

	if ( at + 4 > static_cast < uint64_t > ( bytes.count ( ) ) )
		return 0;

	return static_cast < uint32_t > ( bytes [ static_cast < size_t > ( at ) ] ) | static_cast < uint32_t > ( bytes [ static_cast < size_t > ( at + 1 ) ] ) << 8 | static_cast < uint32_t > ( bytes [ static_cast < size_t > ( at + 2 ) ] ) << 16 | static_cast < uint32_t > ( bytes [ static_cast < size_t > ( at + 3 ) ] ) << 24;

}

void assets::put_u32 ( base::list < uint8_t >& bytes, uint64_t at, uint32_t value ) {

	for ( int32_t k = 0; k < 4 && at + k < static_cast < uint64_t > ( bytes.count ( ) ); k++ )
		bytes [ static_cast < size_t > ( at + k ) ] = static_cast < uint8_t > ( value >> ( k * 8 ) );

}

bool assets::read_vbib_vertices ( const editable_doc& doc, int32_t mesh, int32_t block, base::list < mesh_vertex_data >& out ) {

	if ( block < 0 || block >= doc.blocks.count ( ) || doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( block ) ].raw;
	uint64_t length = static_cast < uint64_t > ( raw.count ( ) );

	if ( length < 16 )
		return false;

	uint64_t table = raw_u32 ( raw, 0 );
	uint32_t count = raw_u32 ( raw, 4 );

	for ( uint32_t b = 0; b < count && b < 256; b++ ) {

		uint64_t at = table + static_cast < uint64_t > ( b ) * vbib_buffer_bytes;

		if ( at + vbib_buffer_bytes > length )
			return false;

		mesh_vertex_data& made = out.emplace ( );
		uint32_t raw_size = raw_u32 ( raw, at + 4 );
		uint64_t attributes = at + 8 + raw_u32 ( raw, at + 8 );
		uint32_t attribute_count = raw_u32 ( raw, at + 12 );
		uint64_t payload = at + 16 + raw_u32 ( raw, at + 16 );
		uint32_t payload_size = raw_u32 ( raw, at + 20 );

		made.mesh = mesh;
		made.buffer = static_cast < int32_t > ( b );
		made.block = block;
		made.descriptor = static_cast < int32_t > ( at );
		made.count = static_cast < int32_t > ( raw_u32 ( raw, at ) );
		made.stride = static_cast < int32_t > ( raw_size & vbib_size_mask );

		for ( uint32_t a = 0; a < attribute_count && attributes + static_cast < uint64_t > ( a + 1 ) * vbib_attribute_bytes <= length; a++ ) {

			uint64_t attribute = attributes + static_cast < uint64_t > ( a ) * vbib_attribute_bytes;
			wchar_t semantic [ vbib_semantic_bytes + 1 ] = { };

			for ( uint32_t k = 0; k < vbib_semantic_bytes && raw [ static_cast < size_t > ( attribute + k ) ]; k++ )
				semantic [ k ] = static_cast < wchar_t > ( raw [ static_cast < size_t > ( attribute + k ) ] );

			note_vertex_field ( made, semantic, raw_u32 ( raw, attribute + vbib_semantic_bytes ), static_cast < int32_t > ( raw_u32 ( raw, attribute + vbib_semantic_bytes + 4 ) ), static_cast < int32_t > ( raw_u32 ( raw, attribute + vbib_semantic_bytes + 8 ) ) );

		}

		if ( made.count <= 0 || made.stride <= 0 || payload + payload_size > length )
			return false;

		const uint8_t* bytes = raw.data ( ) + payload;
		uint64_t available = payload_size;
		base::list < uint8_t > unpacked;
		uint64_t plain = static_cast < uint64_t > ( made.count ) * static_cast < uint64_t > ( made.stride );

		if ( raw_size & vbib_zstd_flag ) {

			if ( !base::zstd_decompress ( bytes, available, unpacked, plain * 2 + 4096 ) )
				return false;

			bytes = unpacked.data ( );
			available = static_cast < uint64_t > ( unpacked.count ( ) );

		}

		if ( available == plain ) {

			made.bytes.resize_raw ( static_cast < size_t > ( plain ) );

			for ( uint64_t k = 0; k < plain; k++ )
				made.bytes [ static_cast < size_t > ( k ) ] = bytes [ k ];

		} else {

			made.meshopt = true;
			made.version = available > 0 ? bytes [ 0 ] & 0x0F : 1;

			if ( !decode_vertices ( bytes, available, made.count, made.stride, made.bytes ) )
				return false;

		}

	}

	return !out.empty ( );

}

bool assets::read_mesh_indices ( const editable_doc& doc, int32_t mesh, base::list < mesh_index_data >& out ) {

	out.clear ( );

	int32_t block = control_block ( doc );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t meshes = tree_child ( tree, tree.root, L"embedded_meshes" );

	if ( meshes < 0 || mesh < 0 || mesh >= tree.items [ static_cast < size_t > ( meshes ) ].children.count ( ) )
		return false;

	int32_t embedded = tree.items [ static_cast < size_t > ( meshes ) ].children [ static_cast < size_t > ( mesh ) ];
	int32_t buffers = tree_child ( tree, embedded, L"m_indexBuffers" );

	auto unpack = [ & ] ( const uint8_t* bytes, uint64_t length, bool zstd, bool meshopt, mesh_index_data& made ) {

		base::list < uint8_t > unpacked;

		if ( zstd ) {

			if ( !base::zstd_decompress ( bytes, length, unpacked, static_cast < uint64_t > ( made.count ) * static_cast < uint64_t > ( made.stride ) * 2 + 4096 ) )
				return false;

			bytes = unpacked.data ( );
			length = static_cast < uint64_t > ( unpacked.count ( ) );

		}

		if ( meshopt ) {

			made.meshopt = true;
			made.version = length > 0 ? bytes [ 0 ] & 0x0F : 1;

			return decode_indices ( bytes, length, made.count, made.values );

		}

		if ( static_cast < uint64_t > ( made.count ) * static_cast < uint64_t > ( made.stride ) > length )
			return false;

		for ( int32_t i = 0; i < made.count; i++ ) {

			const uint8_t* at = bytes + static_cast < size_t > ( i ) * made.stride;

			made.values.push ( made.stride == 2 ? static_cast < uint32_t > ( at [ 0 ] | at [ 1 ] << 8 ) : static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24 );

		}

		return true;

	};

	if ( buffers < 0 ) {

		int32_t vbib = static_cast < int32_t > ( tree_number ( tree, embedded, L"vbib_block", -1.0 ) );

		if ( vbib < 0 || vbib >= doc.blocks.count ( ) || doc.blocks [ static_cast < size_t > ( vbib ) ].structured )
			return false;

		const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( vbib ) ].raw;
		uint64_t table = 8 + raw_u32 ( raw, 8 );
		uint32_t count = raw_u32 ( raw, 12 );

		for ( uint32_t b = 0; b < count && b < 256; b++ ) {

			uint64_t at = table + static_cast < uint64_t > ( b ) * vbib_buffer_bytes;

			if ( at + vbib_buffer_bytes > static_cast < uint64_t > ( raw.count ( ) ) )
				return false;

			mesh_index_data& made = out.emplace ( );
			uint32_t raw_size = raw_u32 ( raw, at + 4 );
			uint64_t payload = at + 16 + raw_u32 ( raw, at + 16 );
			uint32_t payload_size = raw_u32 ( raw, at + 20 );

			made.mesh = mesh;
			made.buffer = static_cast < int32_t > ( b );
			made.block = vbib;
			made.descriptor = static_cast < int32_t > ( at );
			made.count = static_cast < int32_t > ( raw_u32 ( raw, at ) );
			made.stride = static_cast < int32_t > ( raw_size & vbib_size_mask );

			if ( made.count <= 0 || ( made.stride != 2 && made.stride != 4 ) || payload + payload_size > static_cast < uint64_t > ( raw.count ( ) ) )
				return false;

			uint64_t plain = static_cast < uint64_t > ( made.count ) * static_cast < uint64_t > ( made.stride );
			bool zstd = ( raw_size & vbib_zstd_flag ) != 0;

			if ( !unpack ( raw.data ( ) + payload, payload_size, zstd, !zstd && payload_size != plain, made ) )
				return false;

		}

		return !out.empty ( );

	}

	for ( int32_t b = 0; b < tree.items [ static_cast < size_t > ( buffers ) ].children.count ( ); b++ ) {

		int32_t node = tree.items [ static_cast < size_t > ( buffers ) ].children [ static_cast < size_t > ( b ) ];
		mesh_index_data& made = out.emplace ( );

		made.mesh = mesh;
		made.buffer = b;
		made.node = node;
		made.block = static_cast < int32_t > ( tree_number ( tree, node, L"m_nBlockIndex", -1.0 ) );
		made.count = static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementCount", 0.0 ) );
		made.stride = static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementSizeInBytes", 0.0 ) );

		if ( made.block < 0 || made.block >= doc.blocks.count ( ) || made.count <= 0 || ( made.stride != 2 && made.stride != 4 ) )
			return false;

		const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( made.block ) ].raw;

		if ( !unpack ( raw.data ( ), static_cast < uint64_t > ( raw.count ( ) ), tree_number ( tree, node, L"m_bCompressedZSTD", 0.0 ) > 0.5, tree_number ( tree, node, L"m_bMeshoptCompressed", 0.0 ) > 0.5, made ) )
			return false;

	}

	return true;

}

void assets::store_mesh_indices ( editable_doc& doc, const mesh_index_data& data ) {

	int32_t block = control_block ( doc );

	if ( block < 0 || data.block < 0 || data.block >= doc.blocks.count ( ) )
		return;

	base::list < uint8_t > bytes;
	bool packed = false;

	if ( data.meshopt ) {

		encode_indices ( data.values.data ( ), data.values.count ( ), data.version, bytes );
		packed = !bytes.empty ( ) && bytes.count ( ) != static_cast < int32_t > ( data.values.count ( ) * data.stride );

	}

	if ( !packed ) {

		bytes.clear ( );

		for ( uint32_t value : data.values )
			for ( int32_t b = 0; b < data.stride; b++ )
				bytes.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	}

	if ( data.descriptor >= 0 ) {

		base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		while ( raw.count ( ) % 16 )
			raw.push ( 0 );

		uint64_t payload = static_cast < uint64_t > ( raw.count ( ) );
		uint64_t at = static_cast < uint64_t > ( data.descriptor );

		for ( uint8_t value : bytes )
			raw.push ( value );

		uint32_t size_field = raw_u32 ( raw, at + 4 ) & ~vbib_zstd_flag;

		if ( static_cast < int32_t > ( size_field & vbib_size_mask ) != data.stride )
			size_field = ( size_field & ~vbib_size_mask ) | ( static_cast < uint32_t > ( data.stride ) & vbib_size_mask );

		if ( raw_u32 ( raw, at ) != static_cast < uint32_t > ( data.values.count ( ) ) )
			put_u32 ( raw, at, static_cast < uint32_t > ( data.values.count ( ) ) );

		put_u32 ( raw, at + 4, size_field );
		put_u32 ( raw, at + 16, static_cast < uint32_t > ( payload - ( at + 16 ) ) );
		put_u32 ( raw, at + 20, static_cast < uint32_t > ( bytes.count ( ) ) );
		doc.blocks [ static_cast < size_t > ( data.block ) ].changed = true;

		return;

	}

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	const wchar_t* flags [ 2 ] = { L"m_bMeshoptCompressed", L"m_bCompressedZSTD" };

	for ( const wchar_t* flag : flags ) {

		int32_t item = tree_child ( tree, data.node, flag );

		if ( item >= 0 )
			tree_set_bool ( tree, item, packed && flag == flags [ 0 ] );

	}

	set_element_shape ( tree, data.node, data.values.count ( ), data.stride );
	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	doc.blocks [ static_cast < size_t > ( data.block ) ].raw = bytes;
	doc.blocks [ static_cast < size_t > ( data.block ) ].changed = true;

}

bool assets::write_field ( uint8_t* vertex, int32_t offset, int32_t format, int32_t components, const float* values ) {

	if ( offset < 0 )
		return false;

	uint8_t* at = vertex + offset;

	for ( int32_t k = 0; k < components; k++ ) {

		float value = values [ k ];

		if ( format == format_float3 || format == format_float4 || format == format_float2 ) {

			for ( int32_t b = 0; b < 4; b++ )
				at [ k * 4 + b ] = reinterpret_cast < const uint8_t* > ( &value ) [ b ];

		} else if ( format == format_half2 ) {

			uint16_t half = float_to_half ( value );

			at [ k * 2 ] = static_cast < uint8_t > ( half );
			at [ k * 2 + 1 ] = static_cast < uint8_t > ( half >> 8 );

		} else if ( format == format_unorm16x2 ) {

			uint16_t stored = static_cast < uint16_t > ( base::clamp ( static_cast < int32_t > ( math::round ( value * 65535.0f ) ), 0, 65535 ) );

			at [ k * 2 ] = static_cast < uint8_t > ( stored );
			at [ k * 2 + 1 ] = static_cast < uint8_t > ( stored >> 8 );

		} else if ( format == format_snorm16x2 ) {

			int32_t stored = base::clamp ( static_cast < int32_t > ( math::round ( value * 32767.0f ) ), -32767, 32767 );

			at [ k * 2 ] = static_cast < uint8_t > ( stored & 0xFF );
			at [ k * 2 + 1 ] = static_cast < uint8_t > ( ( stored >> 8 ) & 0xFF );

		} else if ( format == format_rgba8_unorm )
			at [ k ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( math::round ( value * 255.0f ) ), 0, 255 ) );
		else if ( format == format_rgba8_uint )
			at [ k ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( value ), 0, 255 ) );
		else
			return false;

	}

	return true;

}

void assets::set_element_shape ( kv3_tree& tree, int32_t node, int32_t count, int32_t stride ) {

	int32_t count_item = tree_child ( tree, node, L"m_nElementCount" );
	int32_t stride_item = tree_child ( tree, node, L"m_nElementSizeInBytes" );

	if ( count_item >= 0 && static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementCount", 0.0 ) ) != count )
		tree_set_number ( tree, count_item, static_cast < double > ( count ) );

	if ( stride_item >= 0 && static_cast < int32_t > ( tree_number ( tree, node, L"m_nElementSizeInBytes", 0.0 ) ) != stride )
		tree_set_number ( tree, stride_item, static_cast < double > ( stride ) );

}

bool assets::mesh_position ( const mesh_vertex_data& data, int32_t vertex, float* out ) {

	if ( data.position_offset < 0 || ( data.position_format != format_float3 && data.position_format != format_float4 ) || vertex < 0 || vertex >= data.count )
		return false;

	const uint8_t* at = data.bytes.data ( ) + static_cast < size_t > ( vertex ) * data.stride + data.position_offset;

	for ( int32_t k = 0; k < 3; k++ ) {

		uint32_t bits = static_cast < uint32_t > ( at [ k * 4 ] ) | static_cast < uint32_t > ( at [ k * 4 + 1 ] ) << 8 | static_cast < uint32_t > ( at [ k * 4 + 2 ] ) << 16 | static_cast < uint32_t > ( at [ k * 4 + 3 ] ) << 24;

		for ( int32_t b = 0; b < 4; b++ )
			reinterpret_cast < uint8_t* > ( &out [ k ] ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

	}

	return true;

}

void assets::set_mesh_position ( mesh_vertex_data& data, int32_t vertex, const float* value ) {

	if ( data.position_offset < 0 || vertex < 0 || vertex >= data.count )
		return;

	uint8_t* at = data.bytes.data ( ) + static_cast < size_t > ( vertex ) * data.stride + data.position_offset;

	for ( int32_t k = 0; k < 3; k++ )
		for ( int32_t b = 0; b < 4; b++ )
			at [ k * 4 + b ] = reinterpret_cast < const uint8_t* > ( &value [ k ] ) [ b ];

}

void assets::store_mesh_vertices ( editable_doc& doc, const mesh_vertex_data& data ) {

	int32_t block = control_block ( doc );

	if ( block < 0 || data.block < 0 || data.block >= doc.blocks.count ( ) )
		return;

	base::list < uint8_t > encoded;
	bool packed = false;

	if ( data.meshopt ) {

		encode_vertices ( data.bytes.data ( ), data.count, data.stride, data.version, encoded );
		packed = !encoded.empty ( ) && encoded.count ( ) != data.bytes.count ( );

	}

	const base::list < uint8_t >& bytes = packed ? encoded : data.bytes;

	if ( data.descriptor >= 0 ) {

		base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		while ( raw.count ( ) % 16 )
			raw.push ( 0 );

		uint64_t payload = static_cast < uint64_t > ( raw.count ( ) );
		uint64_t at = static_cast < uint64_t > ( data.descriptor );

		for ( uint8_t value : bytes )
			raw.push ( value );

		if ( raw_u32 ( raw, at ) != static_cast < uint32_t > ( data.count ) )
			put_u32 ( raw, at, static_cast < uint32_t > ( data.count ) );

		put_u32 ( raw, at + 4, raw_u32 ( raw, at + 4 ) & ~vbib_zstd_flag );
		put_u32 ( raw, at + 16, static_cast < uint32_t > ( payload - ( at + 16 ) ) );
		put_u32 ( raw, at + 20, static_cast < uint32_t > ( bytes.count ( ) ) );
		doc.blocks [ static_cast < size_t > ( data.block ) ].changed = true;

		return;

	}

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	const wchar_t* flags [ 2 ] = { L"m_bMeshoptCompressed", L"m_bCompressedZSTD" };

	for ( const wchar_t* flag : flags ) {

		int32_t item = tree_child ( tree, data.node, flag );

		if ( item >= 0 )
			tree_set_bool ( tree, item, packed && flag == flags [ 0 ] );

	}

	set_element_shape ( tree, data.node, data.count, data.stride );
	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	doc.blocks [ static_cast < size_t > ( data.block ) ].raw = bytes;
	doc.blocks [ static_cast < size_t > ( data.block ) ].changed = true;

}