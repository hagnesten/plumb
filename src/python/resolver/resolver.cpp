#include "python/resolver/resolver.h"
#include "python/lexer/lexer.h"
#include "base/writer/writer.h"

bool python::resolver::listed ( const base::list < int32_t >& names, int32_t name ) const {

	for ( int32_t known : names ) {

		if ( known == name )
			return true;

	}

	return false;

}

int32_t python::resolver::find_local ( int32_t scope, int32_t name ) const {

	const scope_def& owner = code.scopes [ static_cast < size_t > ( scope ) ];

	for ( int32_t i = 0; i < owner.locals.count ( ); i++ ) {

		if ( owner.locals [ static_cast < size_t > ( i ) ] == name )
			return i;

	}

	return -1;

}

void python::resolver::add_local ( int32_t scope, int32_t name ) {

	scope_def& owner = code.scopes [ static_cast < size_t > ( scope ) ];

	if ( owner.type == scope_kind::MODULE )
		return;

	if ( listed ( owner.declared_global, name ) || listed ( owner.declared_nonlocal, name ) )
		return;

	if ( find_local ( scope, name ) < 0 )
		owner.locals.push ( name );

}

bool python::resolver::lexical ( int32_t scope, int32_t name, int32_t hops, node& item ) {

	while ( scope >= 0 ) {

		const scope_def& owner = code.scopes [ static_cast < size_t > ( scope ) ];

		if ( owner.type == scope_kind::MODULE )
			break;

		if ( owner.type == scope_kind::CLASS ) {

			scope = owner.parent;

			continue;

		}

		if ( listed ( owner.declared_global, name ) )
			break;

		int32_t slot = find_local ( scope, name );

		if ( slot >= 0 ) {

			item.bound = binding::LOCAL;
			item.slot = slot;
			item.hops = hops;

			return true;

		}

		hops++;
		scope = owner.parent;

	}

	item.bound = binding::GLOBAL;

	return false;

}

void python::resolver::resolve_name ( int32_t index, int32_t scope ) {

	node& item = code.nodes [ static_cast < size_t > ( index ) ];
	const scope_def& owner = code.scopes [ static_cast < size_t > ( scope ) ];

	if ( owner.type == scope_kind::MODULE || listed ( owner.declared_global, item.name ) ) {

		item.bound = binding::GLOBAL;

		return;

	}

	if ( owner.type == scope_kind::CLASS ) {

		if ( find_local ( scope, item.name ) >= 0 ) {

			item.bound = binding::CLASS_NAME;

			return;

		}

		lexical ( owner.parent, item.name, 0, item );

		return;

	}

	int32_t slot = find_local ( scope, item.name );

	if ( slot >= 0 ) {

		item.bound = binding::LOCAL;
		item.slot = slot;
		item.hops = 0;

		return;

	}

	lexical ( owner.parent, item.name, 1, item );

}

bool python::resolver::walk_items ( const node& item, int32_t scope, bool binding_pass ) {

	for ( int32_t i = 0; i < item.count; i++ ) {

		int32_t child = code.items [ static_cast < size_t > ( item.first + i ) ];

		if ( child >= 0 && !walk ( child, scope, binding_pass ) )
			return false;

	}

	return true;

}

bool python::resolver::walk_function ( int32_t function, int32_t scope, bool binding_pass ) {

	const function_def def = code.functions [ static_cast < size_t > ( function ) ];

	for ( int32_t i = 0; i < def.params; i++ ) {

		int32_t fallback = code.params [ static_cast < size_t > ( def.first_param + i ) ].fallback;

		if ( fallback >= 0 && !walk ( fallback, scope, binding_pass ) )
			return false;

	}

	if ( !binding_pass ) {

		code.scopes [ static_cast < size_t > ( def.scope ) ].parent = scope;

		for ( int32_t i = 0; i < def.params; i++ )
			add_local ( def.scope, code.params [ static_cast < size_t > ( def.first_param + i ) ].name );

	}

	return walk ( def.body, def.scope, binding_pass );

}

bool python::resolver::walk ( int32_t index, int32_t scope, bool binding_pass ) {

	const node item = code.nodes [ static_cast < size_t > ( index ) ];

	switch ( item.type ) {

		case node_kind::NAME:

			if ( binding_pass )
				resolve_name ( index, scope );
			else if ( item.flags & NODE_STORE )
				add_local ( scope, item.name );

			return true;

		case node_kind::GLOBAL:
			return true;

		case node_kind::NONLOCAL: {

			if ( !binding_pass )
				return true;

			for ( int32_t i = 0; i < item.count; i++ ) {

				node probe;
				int32_t name = code.items [ static_cast < size_t > ( item.first + i ) ];

				if ( !lexical ( code.scopes [ static_cast < size_t > ( scope ) ].parent, name, 1, probe ) ) {

					base::writer message;

					message.add ( L"SyntaxError: no binding for nonlocal '" ).add ( code.name_text ( name ) ).add ( L"' found" );

					return set_problem ( error, item.line, item.column, message.text ( ) );

				}

			}

			return true;

		}

		case node_kind::DEF:

			if ( !walk_items ( item, scope, binding_pass ) || !walk ( item.d, scope, binding_pass ) )
				return false;

			return walk_function ( static_cast < int32_t > ( item.number ), scope, binding_pass );

		case node_kind::LAMBDA:
			return walk_function ( static_cast < int32_t > ( item.number ), scope, binding_pass );

		case node_kind::GEN_EXP:

			if ( !walk ( item.a, scope, binding_pass ) )
				return false;

			return walk_function ( static_cast < int32_t > ( item.number ), scope, binding_pass );

		case node_kind::CLASS: {

			if ( !walk_items ( item, scope, binding_pass ) )
				return false;

			if ( item.a >= 0 && !walk ( item.a, scope, binding_pass ) )
				return false;

			if ( !walk ( item.d, scope, binding_pass ) )
				return false;

			int32_t inner = static_cast < int32_t > ( item.number );

			if ( !binding_pass )
				code.scopes [ static_cast < size_t > ( inner ) ].parent = scope;

			return walk ( item.b, inner, binding_pass );

		}

		case node_kind::LIST_COMP:
		case node_kind::SET_COMP:
		case node_kind::DICT_COMP: {

			int32_t inner = static_cast < int32_t > ( item.number );

			if ( !binding_pass )
				code.scopes [ static_cast < size_t > ( inner ) ].parent = scope;

			for ( int32_t i = 0; i < item.count; i++ ) {

				const node clause = code.nodes [ static_cast < size_t > ( code.items [ static_cast < size_t > ( item.first + i ) ] ) ];

				if ( !walk ( clause.b, i == 0 ? scope : inner, binding_pass ) )
					return false;

				if ( !walk ( clause.a, inner, binding_pass ) || !walk_items ( clause, inner, binding_pass ) )
					return false;

			}

			if ( item.a >= 0 && !walk ( item.a, inner, binding_pass ) )
				return false;

			if ( item.b >= 0 && !walk ( item.b, inner, binding_pass ) )
				return false;

			return true;

		}

		default:
			break;

	}

	if ( item.a >= 0 && !walk ( item.a, scope, binding_pass ) )
		return false;

	if ( item.b >= 0 && !walk ( item.b, scope, binding_pass ) )
		return false;

	if ( item.c >= 0 && !walk ( item.c, scope, binding_pass ) )
		return false;

	if ( item.d >= 0 && !walk ( item.d, scope, binding_pass ) )
		return false;

	return walk_items ( item, scope, binding_pass );

}

bool python::resolver::run ( ) {

	int32_t scope = static_cast < int32_t > ( code.nodes [ static_cast < size_t > ( code.root ) ].number );

	if ( !walk ( code.root, scope, false ) )
		return false;

	return walk ( code.root, scope, true );

}
