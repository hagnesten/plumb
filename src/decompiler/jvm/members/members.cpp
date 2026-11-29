#include "decompiler/jvm/members/members.h"
#include "decompiler/java/types/types.h"
#include "loader/jvm/names/names.h"
#include "loader/binary/binary.h"

int32_t decompiler::jvm::pool_text ( java::method_state& state, const jvm_source& from, uint32_t index, bool dotted ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;
	base::writer text;

	if ( from.source->utf8 ( from.owner, index, at, length ) )
		loader::jvm::put_modified ( text, at, length, dotted );

	return java::add_text ( state, text.text ( ) );

}

decompiler::java::java_type decompiler::jvm::descriptor_type ( java::method_state& state, const wchar_t* text ) {

	const wchar_t* at = text;
	const wchar_t* end = text;

	while ( *end )
		end++;

	return java::parse_type ( state, at, end );

}

decompiler::java::java_type decompiler::jvm::class_type ( java::method_state& state, const jvm_source& from, uint32_t index ) {

	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, index );
	java::java_type made;

	if ( !item || item->tag != loader::jvm::POOL_CLASS ) {

		made.kind = java::type_kind::OBJECT;
		made.name = java::add_text ( state, L"java.lang.Object" );

		return made;

	}

	const uint8_t* at = nullptr;
	uint32_t length = 0;
	base::writer text;

	if ( from.source->utf8 ( from.owner, item->a, at, length ) )
		loader::jvm::put_modified ( text, at, length, false );

	if ( text.text ( ) [ 0 ] == L'[' )
		return descriptor_type ( state, text.text ( ) );

	base::writer dotted;

	for ( const wchar_t* c = text.text ( ); *c; c++ )
		dotted.add ( *c == L'/' ? L'.' : *c );

	made.kind = java::type_kind::OBJECT;
	made.name = java::add_text ( state, dotted.text ( ) );

	return made;

}

uint64_t decompiler::jvm::method_target ( const jvm_source& from, uint32_t index ) {

	int32_t method = from.source->resolve ( from.owner, index );

	if ( method < 0 || !from.source->methods [ static_cast < size_t > ( method ) ].body )
		return 0;

	return from.base + from.source->methods [ static_cast < size_t > ( method ) ].code;

}

bool decompiler::jvm::member_of ( java::method_state& state, const jvm_source& from, uint32_t index, java::member_info& out, bool method ) {

	out = java::member_info ( );

	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, index );

	if ( !item || ( item->tag != loader::jvm::POOL_FIELD && item->tag != loader::jvm::POOL_METHOD && item->tag != loader::jvm::POOL_INTERFACE_METHOD ) )
		return false;

	const loader::jvm::pool_entry* pair = from.source->entry ( from.owner, item->b );

	if ( !pair || pair->tag != loader::jvm::POOL_NAME_TYPE )
		return false;

	java::java_type owner = class_type ( state, from, item->a );

	if ( owner.dims ) {

		base::writer shown;

		java::erased_text ( state, owner, shown );
		out.owner = java::add_text ( state, shown.text ( ) );

	} else
		out.owner = owner.name;

	out.name = pool_text ( state, from, pair->a, false );
	out.own = java::same_text_at ( state, out.owner, state.owner );

	base::writer shape;

	utf8_text ( *from.source, from.owner, pair->b, shape );

	if ( !method ) {

		out.type = descriptor_type ( state, shape.text ( ) );

		return true;

	}

	java::method_shape parsed;

	if ( !java::parse_method ( state, shape.text ( ), parsed ) )
		return false;

	out.type = parsed.result;
	out.first_param = state.param_types.count ( );
	out.param_count = parsed.params.count ( );

	for ( const java::java_type& param : parsed.params )
		state.param_types.push ( param );

	out.target = method_target ( from, index );

	return true;

}

int32_t decompiler::jvm::constant_node ( java::method_state& state, const jvm_source& from, uint32_t index ) {

	const loader::jvm::pool_entry* item = from.source->entry ( from.owner, index );

	if ( !item )
		return java::add_int ( state, 0, java::type_kind::INT );

	const loader::jvm::model& source = *from.source;

	switch ( item->tag ) {

		case loader::jvm::POOL_INTEGER:
			return java::add_int ( state, static_cast < int32_t > ( source.u32 ( item->offset + 1 ) ), java::type_kind::INT );

		case loader::jvm::POOL_LONG: {

			uint64_t value = ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 );

			return java::add_int ( state, static_cast < int64_t > ( value ), java::type_kind::LONG );

		}

		case loader::jvm::POOL_FLOAT: {

			int32_t made = java::add_node ( state, java::node_kind::FLOAT );

			java::node_at ( state, made ).real = static_cast < double > ( __builtin_bit_cast ( float, source.u32 ( item->offset + 1 ) ) );
			java::node_at ( state, made ).type = java::kind_type ( java::type_kind::FLOAT );

			return made;

		}

		case loader::jvm::POOL_DOUBLE: {

			int32_t made = java::add_node ( state, java::node_kind::DOUBLE );
			uint64_t value = ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 );

			java::node_at ( state, made ).real = __builtin_bit_cast ( double, value );
			java::node_at ( state, made ).type = java::kind_type ( java::type_kind::DOUBLE );

			return made;

		}

		case loader::jvm::POOL_STRING: {

			int32_t made = java::add_node ( state, java::node_kind::STRING );
			int32_t text = pool_text ( state, from, item->a, false );

			java::node_at ( state, made ).text = text;
			java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.String" );

			return made;

		}

		case loader::jvm::POOL_CLASS: {

			java::java_type type = class_type ( state, from, index );
			int32_t made = java::add_node ( state, java::node_kind::CLASS_LITERAL );

			java::node_at ( state, made ).type = type;

			return made;

		}

		case loader::jvm::POOL_METHOD_TYPE: {

			int32_t text = pool_text ( state, from, item->a, false );
			int32_t made = java::add_node ( state, java::node_kind::METHOD_TYPE );

			java::node_at ( state, made ).text = text;
			java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.invoke.MethodType" );

			return made;

		}

		case loader::jvm::POOL_HANDLE: {

			base::writer shown;

			loader::jvm::pool_comment ( source, from.owner, index, shown );

			int32_t text = java::add_text ( state, shown.text ( ) );
			int32_t made = java::add_node ( state, java::node_kind::METHOD_HANDLE );

			java::node_at ( state, made ).text = text;
			java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.invoke.MethodHandle" );

			return made;

		}

		case loader::jvm::POOL_DYNAMIC: {

			const loader::jvm::pool_entry* pair = source.entry ( from.owner, item->b );
			int32_t made = java::add_node ( state, java::node_kind::DYNAMIC );

			if ( pair && pair->tag == loader::jvm::POOL_NAME_TYPE ) {

				int32_t name = pool_text ( state, from, pair->a, false );
				base::writer shape;

				utf8_text ( source, from.owner, pair->b, shape );

				java::java_type type = descriptor_type ( state, shape.text ( ) );

				java::node_at ( state, made ).member.name = name;
				java::node_at ( state, made ).type = type;

			}

			return made;

		}

		default:
			return java::add_int ( state, 0, java::type_kind::INT );

	}

}
