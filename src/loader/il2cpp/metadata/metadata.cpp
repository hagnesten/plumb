#include "loader/il2cpp/metadata/metadata.h"

uint32_t loader::il2cpp_u32 ( const il2cpp_metadata& m, uint64_t at ) {

	if ( at + 4 > m.size )
		return 0;

	return static_cast < uint32_t > ( m.data [ at ] ) | static_cast < uint32_t > ( m.data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( m.data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( m.data [ at + 3 ] ) << 24;

}

uint16_t loader::il2cpp_u16 ( const il2cpp_metadata& m, uint64_t at ) {

	if ( at + 2 > m.size )
		return 0;

	return static_cast < uint16_t > ( m.data [ at ] | m.data [ at + 1 ] << 8 );

}

bool loader::il2cpp_open ( const uint8_t* data, uint64_t size, il2cpp_metadata& out ) {

	out = il2cpp_metadata ( );
	out.data = data;
	out.size = size;

	if ( size < 0x100 || il2cpp_u32 ( out, 0 ) != 0xFAB11BAFu )
		return false;

	out.version = static_cast < int32_t > ( il2cpp_u32 ( out, 4 ) );

	if ( out.version < 24 || out.version > 31 )
		return false;

	auto pair = [ & ] ( int32_t index ) {

		il2cpp_section made;

		made.offset = il2cpp_u32 ( out, 8 + index * 8ull );
		made.size = il2cpp_u32 ( out, 12 + index * 8ull );

		if ( static_cast < uint64_t > ( made.offset ) + made.size > size )
			made = il2cpp_section ( );

		return made;

	};

	out.strings = pair ( 2 );
	out.methods = pair ( 5 );
	out.parameters = pair ( 10 );
	out.fields = pair ( 11 );
	out.types = pair ( 19 );
	out.images = pair ( 20 );

	if ( out.images.size % 40 ) {

		il2cpp_section later = pair ( 21 );

		if ( later.size && !( later.size % 40 ) )
			out.images = later;

	}

	out.type_size = out.version >= 27 && !( out.types.size % 88 ) ? 88 : ( !( out.types.size % 92 ) ? 92 : 88 );
	out.method_size = out.version >= 31 && !( out.methods.size % 36 ) ? 36 : 32;
	out.field_size = out.version >= 27 && !( out.fields.size % 12 ) ? 12 : 16;

	return out.strings.size && out.types.size && out.methods.size && out.images.size && !( out.types.size % out.type_size ) && !( out.methods.size % out.method_size ) && !( out.images.size % 40 );

}

const char* loader::il2cpp_string ( const il2cpp_metadata& m, int32_t index ) {

	if ( index < 0 || static_cast < uint32_t > ( index ) >= m.strings.size )
		return nullptr;

	uint64_t at = m.strings.offset + static_cast < uint64_t > ( index );
	uint64_t end = static_cast < uint64_t > ( m.strings.offset ) + m.strings.size;

	for ( uint64_t k = at; k < end; k++ ) {

		if ( !m.data [ k ] )
			return reinterpret_cast < const char* > ( m.data + at );

	}

	return nullptr;

}

int32_t loader::il2cpp_type_count ( const il2cpp_metadata& m ) {

	return m.type_size ? static_cast < int32_t > ( m.types.size / m.type_size ) : 0;

}

int32_t loader::il2cpp_method_count ( const il2cpp_metadata& m ) {

	return m.method_size ? static_cast < int32_t > ( m.methods.size / m.method_size ) : 0;

}

int32_t loader::il2cpp_image_count ( const il2cpp_metadata& m ) {

	return static_cast < int32_t > ( m.images.size / 40 );

}

int32_t loader::il2cpp_field_count ( const il2cpp_metadata& m ) {

	return m.field_size ? static_cast < int32_t > ( m.fields.size / m.field_size ) : 0;

}

bool loader::il2cpp_type ( const il2cpp_metadata& m, int32_t index, il2cpp_type_view& out ) {

	out = il2cpp_type_view ( );

	if ( index < 0 || index >= il2cpp_type_count ( m ) )
		return false;

	uint64_t at = m.types.offset + static_cast < uint64_t > ( index ) * m.type_size;
	uint64_t shift = m.type_size == 92 ? 4 : 0;

	out.name = static_cast < int32_t > ( il2cpp_u32 ( m, at ) );
	out.space = static_cast < int32_t > ( il2cpp_u32 ( m, at + 4 ) );
	out.byval = static_cast < int32_t > ( il2cpp_u32 ( m, at + 8 ) );
	out.declaring = static_cast < int32_t > ( il2cpp_u32 ( m, at + 12 + shift ) );
	out.parent = static_cast < int32_t > ( il2cpp_u32 ( m, at + 16 + shift ) );
	out.element = static_cast < int32_t > ( il2cpp_u32 ( m, at + 20 + shift ) );
	out.generic = static_cast < int32_t > ( il2cpp_u32 ( m, at + 24 + shift ) );
	out.flags = il2cpp_u32 ( m, at + 28 + shift );
	out.field_start = static_cast < int32_t > ( il2cpp_u32 ( m, at + 32 + shift ) );
	out.method_start = static_cast < int32_t > ( il2cpp_u32 ( m, at + 36 + shift ) );
	out.method_count = il2cpp_u16 ( m, at + 64 + shift );
	out.field_count = il2cpp_u16 ( m, at + 68 + shift );
	out.bits = il2cpp_u32 ( m, at + 80 + shift );
	out.token = il2cpp_u32 ( m, at + 84 + shift );

	return true;

}

bool loader::il2cpp_method ( const il2cpp_metadata& m, int32_t index, il2cpp_method_view& out ) {

	out = il2cpp_method_view ( );

	if ( index < 0 || index >= il2cpp_method_count ( m ) )
		return false;

	uint64_t at = m.methods.offset + static_cast < uint64_t > ( index ) * m.method_size;
	uint64_t shift = m.method_size == 36 ? 4 : 0;

	out.name = static_cast < int32_t > ( il2cpp_u32 ( m, at ) );
	out.declaring = static_cast < int32_t > ( il2cpp_u32 ( m, at + 4 ) );
	out.returns = static_cast < int32_t > ( il2cpp_u32 ( m, at + 8 ) );
	out.parameter_start = static_cast < int32_t > ( il2cpp_u32 ( m, at + 12 + shift ) );
	out.token = il2cpp_u32 ( m, at + 20 + shift );
	out.flags = il2cpp_u16 ( m, at + 24 + shift );
	out.parameter_count = il2cpp_u16 ( m, at + 30 + shift );

	return true;

}

bool loader::il2cpp_image ( const il2cpp_metadata& m, int32_t index, il2cpp_image_view& out ) {

	out = il2cpp_image_view ( );

	if ( index < 0 || index >= il2cpp_image_count ( m ) )
		return false;

	uint64_t at = m.images.offset + static_cast < uint64_t > ( index ) * 40;

	out.name = static_cast < int32_t > ( il2cpp_u32 ( m, at ) );
	out.type_start = static_cast < int32_t > ( il2cpp_u32 ( m, at + 8 ) );
	out.type_count = static_cast < int32_t > ( il2cpp_u32 ( m, at + 12 ) );

	return true;

}

int32_t loader::il2cpp_field_name ( const il2cpp_metadata& m, int32_t index ) {

	if ( index < 0 || index >= il2cpp_field_count ( m ) )
		return -1;

	return static_cast < int32_t > ( il2cpp_u32 ( m, m.fields.offset + static_cast < uint64_t > ( index ) * m.field_size ) );

}

int32_t loader::il2cpp_parameter_count ( const il2cpp_metadata& m ) {

	return static_cast < int32_t > ( m.parameters.size / 12 );

}

bool loader::il2cpp_parameter ( const il2cpp_metadata& m, int32_t index, il2cpp_parameter_view& out ) {

	out = il2cpp_parameter_view ( );

	if ( index < 0 || index >= il2cpp_parameter_count ( m ) )
		return false;

	uint64_t at = m.parameters.offset + static_cast < uint64_t > ( index ) * 12;

	out.name = static_cast < int32_t > ( il2cpp_u32 ( m, at ) );
	out.token = il2cpp_u32 ( m, at + 4 );
	out.type = static_cast < int32_t > ( il2cpp_u32 ( m, at + 8 ) );

	return true;

}

bool loader::il2cpp_field ( const il2cpp_metadata& m, int32_t index, il2cpp_field_view& out ) {

	out = il2cpp_field_view ( );

	if ( index < 0 || index >= il2cpp_field_count ( m ) )
		return false;

	uint64_t at = m.fields.offset + static_cast < uint64_t > ( index ) * m.field_size;

	out.name = static_cast < int32_t > ( il2cpp_u32 ( m, at ) );
	out.type = static_cast < int32_t > ( il2cpp_u32 ( m, at + 4 ) );
	out.token = il2cpp_u32 ( m, at + ( m.field_size == 16 ? 12 : 8 ) );

	return true;

}