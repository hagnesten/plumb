#include "decompiler/managed/headers/headers.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/attributes/attributes.h"
#include "decompiler/managed/classes/classes.h"
#include "decompiler/managed/expressions/expressions.h"
#include "loader/clr/names/names.h"

decompiler::managed::type_shape decompiler::managed::shape_of_type ( const loader::clr::model& source, int32_t type ) {

	if ( type < 0 || type >= source.types.count ( ) )
		return type_shape::CLASS;

	const loader::clr::type_info& item = source.types [ static_cast < size_t > ( type ) ];

	if ( item.flags & 0x20 )
		return type_shape::INTERFACE_TYPE;

	uint32_t extends = coded_type ( item.extends );

	if ( !extends )
		return type_shape::CLASS;

	if ( type_is ( source, extends, "System", "Enum" ) )
		return type_shape::ENUM;

	if ( type_is ( source, extends, "System", "ValueType" ) )
		return type_shape::STRUCT;

	if ( type_is ( source, extends, "System", "MulticastDelegate" ) )
		return type_shape::DELEGATE;

	return type_shape::CLASS;

}

bool decompiler::managed::interface_owner ( const loader::clr::model& source, int32_t type ) {

	return type >= 0 && type < source.types.count ( ) && ( source.types [ static_cast < size_t > ( type ) ].flags & 0x20 );

}

void decompiler::managed::put_keyword_list ( text_sink& sink, const wchar_t* words ) {

	if ( words && words [ 0 ] )
		sink_put ( sink, words, syntax::KEYWORD );

}

void decompiler::managed::access_text ( uint32_t flags, base::writer& out ) {

	switch ( flags & 7 ) {

		case 1:
			out.add ( L"private " );
			break;

		case 2:
			out.add ( L"private protected " );
			break;

		case 3:
			out.add ( L"internal " );
			break;

		case 4:
			out.add ( L"protected " );
			break;

		case 5:
			out.add ( L"protected internal " );
			break;

		case 6:
			out.add ( L"public " );
			break;

		default:
			break;

	}

}

void decompiler::managed::method_modifiers ( const loader::clr::model& source, int32_t method, base::writer& out ) {

	const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( method ) ];
	uint32_t flags = item.flags;
	const char* name = source.string ( item.name );
	bool dotted = false;

	for ( int32_t i = 1; name [ i ]; i++ )
		dotted = dotted || ( name [ i ] == '.' && name [ 0 ] != '.' );

	if ( interface_owner ( source, item.owner ) )
		return;

	if ( !( dotted && ( flags & 7 ) == 1 ) && !same_text_utf8 ( name, ".cctor" ) )
		access_text ( flags, out );

	if ( flags & 0x10 )
		out.add ( L"static " );

	if ( ( flags & 0x2000 ) || ( item.impl_flags & 0x1000 ) )
		out.add ( L"extern " );

	if ( flags & 0x400 )
		out.add ( L"abstract " );
	else if ( ( flags & 0x40 ) && !dotted ) {

		bool fresh = ( flags & 0x100 ) != 0;
		bool is_final = ( flags & 0x20 ) != 0;

		if ( fresh && !is_final )
			out.add ( L"virtual " );
		else if ( !fresh )
			out.add ( is_final ? L"sealed override " : L"override " );

	}

}

void decompiler::managed::field_modifiers ( uint32_t flags, base::writer& out ) {

	access_text ( flags, out );

	if ( flags & 0x40 )
		out.add ( L"const " );
	else {

		if ( flags & 0x10 )
			out.add ( L"static " );

		if ( flags & 0x20 )
			out.add ( L"readonly " );

	}

}

void decompiler::managed::type_modifiers ( const loader::clr::model& source, int32_t type, base::writer& out ) {

	const loader::clr::type_info& item = source.types [ static_cast < size_t > ( type ) ];
	uint32_t visibility = item.flags & 7;
	type_shape shape = shape_of_type ( source, type );

	switch ( visibility ) {

		case 0:
			out.add ( L"internal " );
			break;

		case 1:
		case 2:
			out.add ( L"public " );
			break;

		case 3:
			out.add ( L"private " );
			break;

		case 4:
			out.add ( L"protected " );
			break;

		case 5:
			out.add ( L"internal " );
			break;

		case 6:
			out.add ( L"private protected " );
			break;

		default:
			out.add ( L"protected internal " );
			break;

	}

	if ( shape == type_shape::CLASS ) {

		bool is_abstract = ( item.flags & 0x80 ) != 0;
		bool is_sealed = ( item.flags & 0x100 ) != 0;

		if ( is_abstract && is_sealed )
			out.add ( L"static " );
		else if ( is_abstract )
			out.add ( L"abstract " );
		else if ( is_sealed )
			out.add ( L"sealed " );

	}

	switch ( shape ) {

		case type_shape::STRUCT:
			out.add ( L"struct" );
			break;

		case type_shape::INTERFACE_TYPE:
			out.add ( L"interface" );
			break;

		case type_shape::ENUM:
			out.add ( L"enum" );
			break;

		case type_shape::DELEGATE:
			out.add ( L"delegate" );
			break;

		default:
			out.add ( L"class" );
			break;

	}

}

int32_t decompiler::managed::inherited_generics ( const loader::clr::model& source, int32_t type ) {

	if ( type < 0 || type >= source.types.count ( ) )
		return 0;

	int32_t outer = source.types [ static_cast < size_t > ( type ) ].enclosing;

	return outer >= 0 ? generic_count ( source, 0x02000000u | static_cast < uint32_t > ( outer + 1 ) ) : 0;

}

void decompiler::managed::declared_generics ( const loader::clr::model& source, uint32_t owner, int32_t skip, base::writer& out ) {

	int32_t count = generic_count ( source, owner );

	if ( count <= skip )
		return;

	out.add ( L'<' );

	for ( int32_t n = skip; n < count; n++ ) {

		if ( n > skip )
			out.add ( L", " );

		bool found = false;

		for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::GENERIC_PARAM ) && !found; r++ ) {

			if ( source.decode_coded ( loader::clr::coded::TYPE_OR_METHOD_DEF, source.cell ( loader::clr::table::GENERIC_PARAM, r, 2 ) ) != owner || source.cell ( loader::clr::table::GENERIC_PARAM, r, 0 ) != static_cast < uint32_t > ( n ) )
				continue;

			uint32_t flags = source.cell ( loader::clr::table::GENERIC_PARAM, r, 1 );

			if ( ( flags & 3 ) == 1 )
				out.add ( L"out " );
			else if ( ( flags & 3 ) == 2 )
				out.add ( L"in " );

			loader::clr::put_utf8 ( out, source.string ( source.cell ( loader::clr::table::GENERIC_PARAM, r, 3 ) ) );
			found = true;

		}

		if ( !found )
			out.add ( L"T" ).number ( n );

	}

	out.add ( L'>' );

}

void decompiler::managed::print_type_name ( const method_state& state, text_sink& sink, int32_t type ) {

	base::writer text;

	put_trimmed ( text, state.source->string ( state.source->types [ static_cast < size_t > ( type ) ].name ) );
	sink_put ( sink, text.text ( ), syntax::TYPE );
	text.clear ( );
	declared_generics ( *state.source, 0x02000000u | static_cast < uint32_t > ( type + 1 ), inherited_generics ( *state.source, type ), text );

	if ( text.size ( ) )
		sink_put ( sink, text.text ( ), syntax::TYPE );

}

void decompiler::managed::print_params ( const method_state& state, text_sink& sink, int32_t method ) {

	const loader::clr::model& source = *state.source;
	bool extension = method >= 0 && has_attribute ( source, 0x06000000u | static_cast < uint32_t > ( method + 1 ), "System.Runtime.CompilerServices", "ExtensionAttribute" );

	sink_put ( sink, L"(" );

	for ( int32_t i = 0; i < state.params.count ( ); i++ ) {

		const sig_type& type = state.params [ static_cast < size_t > ( i ) ];
		base::writer name;
		uint32_t row = param_row ( source, method, i + 1 );
		uint32_t token = row ? 0x08000000u | row : 0;

		if ( i )
			sink_put ( sink, L", " );

		if ( token )
			inline_attributes ( state, sink, token );

		if ( i == 0 && extension ) {

			sink_put ( sink, L"this", syntax::KEYWORD );
			sink_put ( sink, L" " );

		}

		if ( token && has_attribute ( source, token, "System", "ParamArrayAttribute" ) ) {

			sink_put ( sink, L"params", syntax::KEYWORD );
			sink_put ( sink, L" " );

		}

		if ( type.at && type.at < type.end && *type.at == 0x10 ) {

			uint32_t flags = param_flags ( *state.source, method, i + 1 );
			sig_type inner = pointed_type ( state, type );

			sink_put ( sink, ( flags & 2 ) && !( flags & 1 ) ? L"out " : L"ref ", syntax::KEYWORD );
			print_type ( state, sink, inner );

		} else
			print_type ( state, sink, type );

		if ( !param_name ( *state.source, method, i + 1, name ) )
			name.add ( L"A_" ).number ( i + ( state.has_this ? 1 : 0 ) );

		renamed_label ( state, name );
		sink_put ( sink, L" " );
		sink_put ( sink, name.text ( ), syntax::PARAMETER );

		uint32_t flags = row ? source.cell ( loader::clr::table::PARAM, row, 0 ) : 0;
		base::writer value;
		syntax kind = syntax::NUMBER;

		if ( ( flags & 0x1000 ) && constant_text ( source, token, value, kind ) ) {

			base::writer member;
			int64_t number = 0;

			sink_put ( sink, L" = " );

			if ( enum_type ( state, type ) && constant_integer ( source, token, number ) && enum_member ( state, type, number, member ) )
				sink_put ( sink, member.text ( ), syntax::GLOBAL );
			else if ( type.kind == value_kind::VALUE && kind == syntax::KEYWORD && value.size ( ) == 4 && value.text ( ) [ 0 ] == L'n' ) {

				sink_put ( sink, L"default", syntax::KEYWORD );
				sink_put ( sink, L"(" );
				print_type ( state, sink, type );
				sink_put ( sink, L")" );

			} else
				sink_put ( sink, value.text ( ), kind );

		}

	}

	sink_put ( sink, L")" );

}

void decompiler::managed::print_method_header ( const method_state& state, text_sink& sink, int32_t method, const method_state* body ) {

	const loader::clr::model& source = *state.source;
	const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( method ) ];
	const char* name = source.string ( item.name );
	base::writer modifiers;
	uint64_t address = item.body ? item.code : 0;
	wchar_t user [ 200 ];

	method_modifiers ( source, method, modifiers );

	if ( body && body->machine == machine_kind::ASYNC )
		modifiers.add ( L"async " );

	put_keyword_list ( sink, modifiers.text ( ) );

	if ( same_text_utf8 ( name, ".ctor" ) || same_text_utf8 ( name, ".cctor" ) ) {

		base::writer text;

		if ( item.owner >= 0 )
			put_trimmed ( text, source.string ( source.types [ static_cast < size_t > ( item.owner ) ].name ) );

		sink_put ( sink, text.text ( ), syntax::FUNCTION, address );
		print_params ( state, sink, method );

		if ( body && body->chained >= 0 ) {

			const il_node& call = body->nodes [ static_cast < size_t > ( body->chained ) ];

			if ( call.shape == call_shape::THIS_CTOR || call.count ) {

				sink_put ( sink, L" : " );
				sink_put ( sink, call.shape == call_shape::THIS_CTOR ? L"this" : L"base", syntax::KEYWORD, call.target );
				sink_put ( sink, L"(" );
				print_arguments ( *body, sink, call, 0, call.count );
				sink_put ( sink, L")" );

			}

		}

		return;

	}

	base::writer text;

	print_type ( state, sink, state.result );
	sink_put ( sink, L" " );

	if ( address && state.names && state.names->user_label ( address, user, 200 ) )
		text.add ( user );
	else
		loader::clr::put_utf8 ( text, name );

	sink_put ( sink, text.text ( ), syntax::FUNCTION, address );
	text.clear ( );
	declared_generics ( source, 0x06000000u | static_cast < uint32_t > ( method + 1 ), 0, text );

	if ( text.size ( ) )
		sink_put ( sink, text.text ( ), syntax::TYPE );

	print_params ( state, sink, method );
	print_constraints ( state, sink, 0x06000000u | static_cast < uint32_t > ( method + 1 ) );

}

void decompiler::managed::print_type_header ( const method_state& state, text_sink& sink, int32_t type ) {

	const loader::clr::model& source = *state.source;
	const loader::clr::type_info& item = source.types [ static_cast < size_t > ( type ) ];
	type_shape shape = shape_of_type ( source, type );
	base::writer modifiers;

	type_modifiers ( source, type, modifiers );
	modifiers.add ( L" " );
	put_keyword_list ( sink, modifiers.text ( ) );
	print_type_name ( state, sink, type );

	if ( shape == type_shape::ENUM || shape == type_shape::DELEGATE )
		return;

	int32_t listed = 0;
	uint32_t extends = coded_type ( item.extends );

	if ( extends && shape == type_shape::CLASS && !type_is ( source, extends, "System", "Object" ) ) {

		sink_put ( sink, L" : " );
		print_token_type ( state, sink, extends );
		listed++;

	}

	uint32_t row = static_cast < uint32_t > ( type + 1 );

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::INTERFACE_IMPL ); r++ ) {

		if ( source.cell ( loader::clr::table::INTERFACE_IMPL, r, 0 ) != row )
			continue;

		uint32_t token = source.decode_coded ( loader::clr::coded::TYPE_DEF_OR_REF, source.cell ( loader::clr::table::INTERFACE_IMPL, r, 1 ) );

		if ( !token )
			continue;

		sink_put ( sink, listed ? L", " : L" : " );
		print_token_type ( state, sink, token );
		listed++;

	}

	print_constraints ( state, sink, 0x02000000u | row );

}

int32_t decompiler::managed::open_context ( const method_state& state, text_sink& sink, int32_t type, bool self, uint64_t address ) {

	const loader::clr::model& source = *state.source;
	int32_t chain [ 32 ];
	int32_t depth = 0;
	int32_t opened = 0;

	for ( int32_t at = self ? type : ( type >= 0 ? source.types [ static_cast < size_t > ( type ) ].enclosing : -1 ); at >= 0 && depth < 32; at = source.types [ static_cast < size_t > ( at ) ].enclosing )
		chain [ depth++ ] = at;

	int32_t outer = type;

	while ( outer >= 0 && source.types [ static_cast < size_t > ( outer ) ].enclosing >= 0 )
		outer = source.types [ static_cast < size_t > ( outer ) ].enclosing;

	const char* space = outer >= 0 ? source.string ( source.types [ static_cast < size_t > ( outer ) ].space ) : "";

	if ( space [ 0 ] ) {

		base::writer text;

		loader::clr::put_utf8 ( text, space );
		sink_begin ( sink, address );
		sink_put ( sink, L"namespace ", syntax::KEYWORD );
		sink_put ( sink, text.text ( ) );
		sink_end ( sink );
		sink_line ( sink, L"{", syntax::PLAIN, address );
		sink.indent++;
		opened++;

	}

	for ( int32_t i = depth - 1; i >= 0; i-- ) {

		method_state view;

		view.source = state.source;
		view.file = state.file;
		view.owner = chain [ i ];
		sink_begin ( sink, address );
		print_type_header ( view, sink, chain [ i ] );
		sink_end ( sink );
		sink_line ( sink, L"{", syntax::PLAIN, address );
		sink.indent++;
		opened++;

	}

	return opened;

}

void decompiler::managed::close_context ( text_sink& sink, int32_t count, uint64_t address ) {

	for ( int32_t i = 0; i < count; i++ ) {

		sink.indent--;
		sink_line ( sink, L"}", syntax::PLAIN, address );

	}

}
