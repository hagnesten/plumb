#include "assets/resource_writer/resource_writer.h"
#include "assets/writers/writers.h"

bool assets::read_resource_blocks ( const uint8_t* data, uint64_t size, base::list < resource_block_out >& out, uint16_t& version ) {

	out.clear ( );
	version = 0;

	auto u16 = [ & ] ( uint64_t at ) { return static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ); };
	auto u32 = [ & ] ( uint64_t at ) { return u16 ( at ) | ( u16 ( at + 2 ) << 16 ); };

	if ( !data || size < resource_header_size || u16 ( 4 ) != resource_header_version )
		return false;

	version = static_cast < uint16_t > ( u16 ( 6 ) );

	uint64_t table = 8 + static_cast < uint64_t > ( u32 ( 8 ) );
	uint32_t count = u32 ( 12 );

	if ( count > resource_write_block_limit || table + static_cast < uint64_t > ( count ) * resource_entry_size > size )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t entry = table + static_cast < uint64_t > ( i ) * resource_entry_size;
		uint64_t at = entry + 4 + u32 ( entry + 4 );
		uint64_t length = u32 ( entry + 8 );

		if ( at + length > size )
			return false;

		resource_block_out& block = out.emplace ( );

		block.fourcc = u32 ( entry );

		for ( uint64_t k = 0; k < length; k++ )
			block.data.push ( data [ at + k ] );

	}

	return true;

}

void assets::write_resource ( const base::list < resource_block_out >& blocks, uint16_t version, base::list < uint8_t >& out ) {

	out.clear ( );
	put_u32 ( out, 0 );
	put_u16 ( out, resource_header_version );
	put_u16 ( out, version );
	put_u32 ( out, 8 );
	put_u32 ( out, static_cast < uint32_t > ( blocks.count ( ) ) );

	uint32_t table = resource_header_size;
	uint32_t at = table + static_cast < uint32_t > ( blocks.count ( ) ) * resource_entry_size;

	base::list < uint32_t > starts;

	for ( const resource_block_out& block : blocks ) {

		at = ( at + 15u ) & ~15u;
		starts.push ( at );
		at += static_cast < uint32_t > ( block.data.count ( ) );

	}

	for ( int32_t i = 0; i < blocks.count ( ); i++ ) {

		uint32_t entry = table + static_cast < uint32_t > ( i ) * resource_entry_size;

		put_u32 ( out, blocks [ static_cast < size_t > ( i ) ].fourcc );
		put_u32 ( out, starts [ static_cast < size_t > ( i ) ] - ( entry + 4 ) );
		put_u32 ( out, static_cast < uint32_t > ( blocks [ static_cast < size_t > ( i ) ].data.count ( ) ) );

	}

	for ( int32_t i = 0; i < blocks.count ( ); i++ ) {

		while ( static_cast < uint32_t > ( out.count ( ) ) < starts [ static_cast < size_t > ( i ) ] )
			out.push ( 0 );

		put_bytes ( out, blocks [ static_cast < size_t > ( i ) ].data );

	}

	uint32_t total = static_cast < uint32_t > ( out.count ( ) );

	for ( int32_t i = 0; i < 4; i++ )
		out [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( total >> ( i * 8 ) );

}

void assets::build_particle_resource ( const uint8_t* original, uint64_t original_size, const base::list < uint8_t >& kv3, base::list < uint8_t >& out ) {

	base::list < resource_block_out > blocks;
	uint16_t version = 0;
	bool replaced = false;

	if ( original && read_resource_blocks ( original, original_size, blocks, version ) ) {

		for ( resource_block_out& block : blocks ) {

			if ( block.fourcc == resource_data_fourcc ) {

				block.data = kv3;
				replaced = true;

			}

		}

	} else
		blocks.clear ( );

	if ( !replaced ) {

		resource_block_out& data_block = blocks.emplace ( );

		data_block.fourcc = resource_data_fourcc;
		data_block.data = kv3;

	}

	write_resource ( blocks, version, out );

}