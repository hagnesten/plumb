#include "decompiler/java/headers/headers.h"
#include "decompiler/java/expressions/expressions.h"
#include "decompiler/java/types/types.h"

void decompiler::java::print_access ( text_sink& sink, uint32_t access, bool method, bool interface_owner ) {

	auto put = [ & ] ( const wchar_t* word ) {

		sink_put ( sink, word, syntax::KEYWORD );
		sink_put ( sink, L" " );

	};

	if ( ( access & 0x0001 ) && !interface_owner )
		put ( L"public" );

	if ( access & 0x0002 )
		put ( L"private" );

	if ( access & 0x0004 )
		put ( L"protected" );

	if ( access & 0x0008 )
		put ( L"static" );

	if ( access & 0x0010 )
		put ( L"final" );

	if ( method && ( access & 0x0020 ) )
		put ( L"synchronized" );

	if ( !method && ( access & 0x0040 ) )
		put ( L"volatile" );

	if ( !method && ( access & 0x0080 ) )
		put ( L"transient" );

	if ( method && ( access & 0x0100 ) )
		put ( L"native" );

	if ( ( access & 0x0400 ) && !interface_owner )
		put ( L"abstract" );

	if ( method && ( access & 0x0800 ) )
		put ( L"strictfp" );

}

void decompiler::java::param_label ( const method_state& state, int32_t index, base::writer& out ) {

	for ( const variable_info& item : state.variables ) {

		if ( item.parameter && item.param_index == index && item.name >= 0 ) {

			out.add ( text_at ( state, item.name ) );

			return;

		}

	}

	if ( index < state.param_names.count ( ) && state.param_names [ static_cast < size_t > ( index ) ] >= 0 ) {

		out.add ( text_at ( state, state.param_names [ static_cast < size_t > ( index ) ] ) );

		return;

	}

	if ( index < state.param_storage.count ( ) ) {

		for ( const debug_local& local : state.debug ) {

			if ( local.storage == state.param_storage [ static_cast < size_t > ( index ) ] && local.start <= state.code && local.end > state.code ) {

				out.add ( text_at ( state, local.name ) );

				return;

			}

		}

	}

	out.add ( L"arg" ).number ( index );

}

void decompiler::java::print_signature ( const method_state& state, text_sink& sink, const signature_parts& parts ) {

	if ( state.is_init ) {

		sink_put ( sink, L"static", syntax::KEYWORD );

		return;

	}

	uint32_t access = parts.access;

	if ( parts.interface_owner )
		access &= ~0x0400u;

	print_access ( sink, access & ~0x20000u, true, parts.interface_owner );

	if ( parts.interface_owner && parts.body && !( parts.access & 0x0008 ) && !( parts.access & 0x0002 ) ) {

		sink_put ( sink, L"default", syntax::KEYWORD );
		sink_put ( sink, L" " );

	}

	if ( parts.type_params && parts.type_params [ 0 ] ) {

		sink_put ( sink, parts.type_params, syntax::TYPE );
		sink_put ( sink, L" " );

	}

	if ( !state.is_ctor ) {

		print_type ( state, sink, state.result );
		sink_put ( sink, L" " );
		sink_put ( sink, text_at ( state, state.method_name ), syntax::FUNCTION, state.code );

	} else {

		base::writer shown;

		simple_name ( text_at ( state, state.owner ), shown );

		const wchar_t* text = shown.text ( );
		int32_t start = 0;

		for ( int32_t i = 0; text [ i ]; i++ ) {

			if ( text [ i ] == L'.' )
				start = i + 1;

		}

		sink_put ( sink, text + start, syntax::FUNCTION, state.code );

	}

	sink_put ( sink, L"(" );

	bool varargs = ( parts.access & 0x0080 ) != 0;

	for ( int32_t i = 0; i < state.params.count ( ); i++ ) {

		if ( i )
			sink_put ( sink, L", " );

		java_type type = state.params [ static_cast < size_t > ( i ) ];

		for ( const variable_info& variable : state.variables ) {

			if ( variable.parameter && variable.param_index == i && variable.type.generic >= 0 && type.generic < 0 )
				type = variable.type;

		}

		if ( varargs && i == state.params.count ( ) - 1 && type.dims && type.generic < 0 ) {

			print_type ( state, sink, element_type ( type ) );
			sink_put ( sink, L"..." );

		} else
			print_type ( state, sink, type );

		base::writer label;

		param_label ( state, i, label );
		sink_put ( sink, L" " );
		sink_put ( sink, label.text ( ), syntax::PARAMETER );

	}

	sink_put ( sink, L")" );

	for ( int32_t i = 0; i < parts.throws.count ( ); i++ ) {

		sink_put ( sink, i ? L", " : L" " );

		if ( !i ) {

			sink_put ( sink, L"throws", syntax::KEYWORD );
			sink_put ( sink, L" " );

		}

		print_type ( state, sink, parts.throws [ static_cast < size_t > ( i ) ] );

	}

}

void decompiler::java::print_failure ( text_sink& sink, const method_state& state, const wchar_t* what, int32_t size, uint64_t address ) {

	base::writer text;

	text.add ( L"// Couldn't rebuild Java from this method's " ).add ( what ).add ( L" (" ).number ( size ).add ( L" bytes)" );

	if ( state.problem )
		text.add ( L": " ).add ( state.problem );

	text.add ( L"; the listing has the instructions." );
	sink_line ( sink, text.text ( ), syntax::COMMENT, address );

}
