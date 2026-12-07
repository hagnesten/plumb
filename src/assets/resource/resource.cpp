#include "assets/resource/resource.h"
#include "assets/model/model.h"

bool assets::read_resource ( const uint8_t* data, uint64_t size, resource_info& out ) {

	out = resource_info ( );

	if ( size < 16 )
		return false;

	out.file_size = read_u32 ( data );
	out.header_version = read_u16 ( data + 4 );
	out.version = read_u16 ( data + 6 );

	uint64_t table = 8 + static_cast < uint64_t > ( read_u32 ( data + 8 ) );
	uint32_t count = read_u32 ( data + 12 );

	if ( out.header_version != 12 || table > size || count > resource_block_limit )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = table + static_cast < uint64_t > ( i ) * 12;

		if ( at + 12 > size )
			return false;

		resource_block& block = out.blocks.emplace ( );

		for ( int32_t k = 0; k < 4; k++ )
			block.name [ k ] = static_cast < char > ( data [ at + k ] );

		block.offset = at + 4 + read_u32 ( data + at + 4 );
		block.size = read_u32 ( data + at + 8 );

		if ( block.offset + block.size > size )
			return false;

	}

	for ( const resource_block& block : out.blocks ) {

		if ( block.name [ 0 ] == 'R' && block.name [ 1 ] == 'E' && block.name [ 2 ] == 'R' && block.name [ 3 ] == 'L' )
			read_references ( data, size, block, out.references );

	}

	return true;

}

bool assets::read_references ( const uint8_t* data, uint64_t size, const resource_block& block, base::list < resource_reference >& out ) {

	if ( block.size < 8 )
		return false;

	uint64_t entries = block.offset + read_u32 ( data + block.offset );
	uint32_t count = read_u32 ( data + block.offset + 4 );

	if ( count > resource_reference_limit )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = entries + static_cast < uint64_t > ( i ) * 16;

		if ( at + 16 > size )
			return false;

		uint64_t name_at = at + 8 + read_u32 ( data + at + 8 );
		resource_reference& made = out.emplace ( );
		base::list < wchar_t > name;

		made.id = read_u64 ( data + at );

		for ( uint64_t k = name_at; k < size && data [ k ]; k++ )
			name.push ( static_cast < wchar_t > ( data [ k ] ) );

		name.push ( 0 );
		made.name.set ( name.data ( ) );

	}

	return true;

}

int32_t assets::kv3_version ( const uint8_t* data, uint64_t size ) {

	if ( size < 4 )
		return 0;

	uint32_t magic = read_u32 ( data );

	if ( magic == kv3_magic_legacy )
		return kv3_version_legacy;

	if ( ( magic & 0xFFFFFF00u ) == 0x4B563300u )
		return static_cast < int32_t > ( magic & 0xFF );

	return 0;

}

bool assets::block_is_kv3 ( const uint8_t* data, uint64_t size, const resource_block& block ) {

	return block.offset + block.size <= size && kv3_version ( data + block.offset, block.size ) > 0;

}