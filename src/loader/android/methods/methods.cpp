#include "loader/android/methods/methods.h"
#include "loader/dex/dex.h"

bool loader::dex_view_open ( const uint8_t* data, uint64_t size, dex_view& out ) {

	out = dex_view ( );

	if ( !dex_header ( data, size ) )
		return false;

	out.data = data;
	out.size = size;
	out.strings = dex_view_u32 ( out, 56 );
	out.string_ids = dex_view_u32 ( out, 60 );
	out.types = dex_view_u32 ( out, 64 );
	out.type_ids = dex_view_u32 ( out, 68 );
	out.protos = dex_view_u32 ( out, 72 );
	out.proto_ids = dex_view_u32 ( out, 76 );
	out.methods = dex_view_u32 ( out, 88 );
	out.method_ids = dex_view_u32 ( out, 92 );
	out.classes = dex_view_u32 ( out, 96 );
	out.class_defs = dex_view_u32 ( out, 100 );

	return static_cast < uint64_t > ( out.string_ids ) + out.strings * 4ull <= size && static_cast < uint64_t > ( out.type_ids ) + out.types * 4ull <= size && static_cast < uint64_t > ( out.proto_ids ) + out.protos * 12ull <= size && static_cast < uint64_t > ( out.method_ids ) + out.methods * 8ull <= size && static_cast < uint64_t > ( out.class_defs ) + out.classes * 32ull <= size;

}

uint32_t loader::dex_view_u32 ( const dex_view& dex, uint64_t at ) {

	if ( at + 4 > dex.size )
		return 0;

	return dex_read32 ( dex.data + at );

}

uint32_t loader::dex_view_u16 ( const dex_view& dex, uint64_t at ) {

	if ( at + 2 > dex.size )
		return 0;

	return static_cast < uint32_t > ( dex.data [ at ] ) | static_cast < uint32_t > ( dex.data [ at + 1 ] ) << 8;

}

uint32_t loader::dex_view_uleb ( const dex_view& dex, uint64_t& at ) {

	uint32_t value = 0;

	for ( int32_t shift = 0; shift < 35 && at < dex.size; shift += 7 ) {

		uint8_t byte = dex.data [ at++ ];

		value |= static_cast < uint32_t > ( byte & 0x7F ) << shift;

		if ( !( byte & 0x80 ) )
			break;

	}

	return value;

}

bool loader::dex_view_string ( const dex_view& dex, uint32_t index, base::writer& out ) {

	if ( index >= dex.strings )
		return false;

	uint64_t at = dex_view_u32 ( dex, dex.string_ids + index * 4ull );

	if ( at >= dex.size )
		return false;

	dex_view_uleb ( dex, at );

	uint64_t end = at;

	while ( end < dex.size && dex.data [ end ] )
		end++;

	uint16_t units [ 512 ];
	int32_t count = dex_mutf8_units ( dex.data + at, base::min ( end - at, static_cast < uint64_t > ( 1000 ) ), units, 512 );

	dex_put_units ( out, units, count, false );

	return true;

}

bool loader::dex_view_type ( const dex_view& dex, uint32_t index, base::writer& out ) {

	if ( index >= dex.types )
		return false;

	return dex_view_string ( dex, dex_view_u32 ( dex, dex.type_ids + index * 4ull ), out );

}

bool loader::dex_view_method ( const dex_view& dex, uint32_t index, base::writer& out ) {

	if ( index >= dex.methods )
		return false;

	uint64_t at = dex.method_ids + index * 8ull;
	uint32_t owner = dex_view_u16 ( dex, at );
	uint32_t proto = dex_view_u16 ( dex, at + 2 );
	uint32_t name = dex_view_u32 ( dex, at + 4 );

	if ( !dex_view_type ( dex, owner, out ) )
		return false;

	out.add ( L"->" );

	if ( !dex_view_string ( dex, name, out ) || proto >= dex.protos )
		return false;

	uint64_t proto_at = dex.proto_ids + proto * 12ull;
	uint32_t result = dex_view_u32 ( dex, proto_at + 4 );
	uint32_t parameters = dex_view_u32 ( dex, proto_at + 8 );

	out.add ( L"(" );

	if ( parameters && parameters + 4ull <= dex.size ) {

		uint32_t count = dex_view_u32 ( dex, parameters );

		for ( uint32_t i = 0; i < count && i < 255; i++ )
			dex_view_type ( dex, dex_view_u16 ( dex, parameters + 4ull + i * 2ull ), out );

	}

	out.add ( L")" );

	return dex_view_type ( dex, result, out );

}

bool loader::dex_view_class_methods ( const dex_view& dex, uint32_t class_def, base::list < uint32_t >& out ) {

	out.clear ( );

	if ( class_def >= dex.classes )
		return false;

	uint64_t data = dex_view_u32 ( dex, dex.class_defs + class_def * 32ull + 24 );

	if ( !data )
		return true;

	if ( data >= dex.size )
		return false;

	uint64_t at = data;
	uint32_t statics = dex_view_uleb ( dex, at );
	uint32_t instances = dex_view_uleb ( dex, at );
	uint32_t directs = dex_view_uleb ( dex, at );
	uint32_t virtuals = dex_view_uleb ( dex, at );

	if ( static_cast < uint64_t > ( statics ) + instances > dex.size || static_cast < uint64_t > ( directs ) + virtuals > 65536 )
		return false;

	for ( uint32_t i = 0; i < statics + instances; i++ ) {

		dex_view_uleb ( dex, at );
		dex_view_uleb ( dex, at );

	}

	for ( int32_t group = 0; group < 2; group++ ) {

		uint32_t count = group ? virtuals : directs;
		uint32_t index = 0;

		for ( uint32_t i = 0; i < count; i++ ) {

			index += dex_view_uleb ( dex, at );
			dex_view_uleb ( dex, at );
			dex_view_uleb ( dex, at );
			out.push ( index );

		}

	}

	return at <= dex.size;

}