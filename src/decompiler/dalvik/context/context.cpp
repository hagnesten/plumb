#include "decompiler/dalvik/context/context.h"
#include "decompiler/java/types/types.h"

bool decompiler::dalvik::source_for ( const loader::dex_image& image, const loader::binary& file, int32_t method, dex_source& out ) {

	if ( method < 0 || method >= image.methods.count ( ) )
		return false;

	const loader::dex_method& item = image.methods [ static_cast < size_t > ( method ) ];

	if ( item.part >= image.parts.size ( ) )
		return false;

	out.image = &image;
	out.file = &file;
	out.part = &image.parts [ item.part ];
	out.method = method;
	out.method_id = item.method;
	out.def = item.def;
	out.access = item.access;

	return true;

}

void decompiler::dalvik::type_text ( const loader::dex_part& part, uint32_t index, base::writer& out ) {

	loader::dex_type ( part, index, out );

}

decompiler::java::java_type decompiler::dalvik::type_of ( java::method_state& state, const loader::dex_part& part, uint32_t index ) {

	base::writer text;

	loader::dex_type ( part, index, text );

	const wchar_t* at = text.text ( );
	const wchar_t* end = at + text.size ( );

	if ( !text.size ( ) || ( *at != L'L' && *at != L'[' && text.size ( ) != 1 ) )
		return java::object_type ( state, L"java.lang.Object" );

	return java::parse_type ( state, at, end );

}

int32_t decompiler::dalvik::string_of ( java::method_state& state, const loader::dex_part& part, uint32_t index ) {

	base::writer text;

	loader::dex_string ( part, index, text, false );

	return java::add_text ( state, text.text ( ) );

}

int32_t decompiler::dalvik::dotted_class ( java::method_state& state, const loader::dex_part& part, uint32_t type ) {

	java::java_type made = type_of ( state, part, type );

	if ( made.dims || made.kind != java::type_kind::OBJECT ) {

		base::writer shown;

		java::erased_text ( state, made, shown );

		return java::add_text ( state, shown.text ( ) );

	}

	return made.name;

}

bool decompiler::dalvik::proto_of ( java::method_state& state, const loader::dex_part& part, uint32_t proto, java::java_type& result, base::list < java::java_type >& params ) {

	params.clear ( );

	if ( proto >= part.proto_count )
		return false;

	uint64_t at = part.proto_ids + proto * 12ull;
	uint32_t returned = loader::dex_u32 ( part, at + 4 );
	uint32_t list = loader::dex_u32 ( part, at + 8 );

	result = type_of ( state, part, returned );

	if ( !list )
		return true;

	uint64_t where = loader::dex_data ( part, list );

	if ( !where || where + 4 > part.size )
		return false;

	uint32_t count = loader::dex_u32 ( part, where );

	for ( uint32_t i = 0; i < count && i < 256; i++ )
		params.push ( type_of ( state, part, loader::dex_u16 ( part, where + 4 + i * 2ull ) ) );

	return true;

}

uint32_t decompiler::dalvik::method_class ( const loader::dex_part& part, uint32_t method ) {

	return loader::dex_u16 ( part, part.method_ids + method * 8ull );

}

uint32_t decompiler::dalvik::method_proto ( const loader::dex_part& part, uint32_t method ) {

	return loader::dex_u16 ( part, part.method_ids + method * 8ull + 2 );

}

uint32_t decompiler::dalvik::method_name ( const loader::dex_part& part, uint32_t method ) {

	return loader::dex_u32 ( part, part.method_ids + method * 8ull + 4 );

}

bool decompiler::dalvik::field_of ( java::method_state& state, const dex_source& from, uint32_t index, java::member_info& out ) {

	out = java::member_info ( );

	const loader::dex_part& part = *from.part;

	if ( index >= part.field_count )
		return false;

	uint64_t at = part.field_ids + index * 8ull;

	out.owner = dotted_class ( state, part, loader::dex_u16 ( part, at ) );
	out.type = type_of ( state, part, loader::dex_u16 ( part, at + 2 ) );
	out.name = string_of ( state, part, loader::dex_u32 ( part, at + 4 ) );
	out.own = java::same_text_at ( state, out.owner, state.owner );

	return true;

}

bool decompiler::dalvik::method_of ( java::method_state& state, const dex_source& from, uint32_t index, java::member_info& out ) {

	out = java::member_info ( );

	const loader::dex_part& part = *from.part;

	if ( index >= part.method_count )
		return false;

	base::list < java::java_type > params;
	java::java_type result;

	out.owner = dotted_class ( state, part, method_class ( part, index ) );
	out.name = string_of ( state, part, method_name ( part, index ) );

	if ( !proto_of ( state, part, method_proto ( part, index ), result, params ) )
		return false;

	out.type = result;
	out.first_param = state.param_types.count ( );
	out.param_count = params.count ( );
	out.own = java::same_text_at ( state, out.owner, state.owner );
	out.target = loader::dex_method_code ( *from.image, part.index, index );

	for ( const java::java_type& param : params )
		state.param_types.push ( param );

	return true;

}

uint64_t decompiler::dalvik::class_def ( const loader::dex_part& part, uint32_t def ) {

	return part.class_defs + def * 32ull;

}

bool decompiler::dalvik::class_members ( const loader::dex_part& part, uint32_t def, base::list < class_member >& out ) {

	out.clear ( );

	if ( def >= part.class_count )
		return false;

	uint32_t data = loader::dex_u32 ( part, class_def ( part, def ) + 24 );
	uint64_t at = loader::dex_data ( part, data );

	if ( !at )
		return true;

	loader::dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = at;

	uint32_t statics = r.uleb ( );
	uint32_t instances = r.uleb ( );
	uint32_t directs = r.uleb ( );
	uint32_t virtuals = r.uleb ( );
	uint32_t index = 0;

	for ( uint32_t f = 0; f < statics + instances && !r.failed && f < 0x100000; f++ ) {

		if ( f == statics )
			index = 0;

		class_member& made = out.emplace ( );

		index += r.uleb ( );
		made.index = index;
		made.access = r.uleb ( );

	}

	index = 0;

	for ( uint32_t m = 0; m < directs + virtuals && !r.failed && m < 0x100000; m++ ) {

		if ( m == directs )
			index = 0;

		class_member& made = out.emplace ( );

		index += r.uleb ( );
		made.index = index;
		made.access = r.uleb ( );
		made.code = r.uleb ( );
		made.method = true;
		made.direct = m < directs;

	}

	return !r.failed;

}

int32_t decompiler::dalvik::find_method ( const loader::dex_image& image, uint32_t part, uint32_t method ) {

	for ( int32_t i = 0; i < image.methods.count ( ); i++ ) {

		const loader::dex_method& item = image.methods [ static_cast < size_t > ( i ) ];

		if ( item.part == part && item.method == method )
			return i;

	}

	return -1;

}
