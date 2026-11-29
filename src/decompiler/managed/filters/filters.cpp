#include "decompiler/managed/filters/filters.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/body/body.h"

int32_t decompiler::managed::filter_lookup ( const method_state& state, const filter_scope_env& env, int32_t node ) {

	if ( node < 0 )
		return -1;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind != node_kind::SLOT && item.kind != node_kind::TEMP )
		return -1;

	for ( int32_t i = env.kinds.count ( ) - 1; i >= 0; i-- ) {

		if ( env.kinds [ static_cast < size_t > ( i ) ] == static_cast < int32_t > ( item.kind ) && env.indexes [ static_cast < size_t > ( i ) ] == item.value )
			return env.values [ static_cast < size_t > ( i ) ];

	}

	return -1;

}

int32_t decompiler::managed::substitute ( method_state& state, const filter_scope_env& env, int32_t node, int32_t depth ) {

	if ( node < 0 || depth > 64 )
		return node;

	int32_t found = filter_lookup ( state, env, node );

	if ( found >= 0 )
		return found;

	il_node copy = state.nodes [ static_cast < size_t > ( node ) ];

	if ( copy.kind == node_kind::NEW_OBJECT || copy.kind == node_kind::NEW_ARRAY )
		return node;

	if ( copy.kind == node_kind::COMPARE && ( copy.op == op_kind::NE || copy.op == op_kind::EQ ) && copy.b >= 0 && ( state.nodes [ static_cast < size_t > ( copy.b ) ].kind == node_kind::INT || state.nodes [ static_cast < size_t > ( copy.b ) ].kind == node_kind::BOOL ) && !state.nodes [ static_cast < size_t > ( copy.b ) ].value ) {

		int32_t inner = substitute ( state, env, copy.a, depth + 1 );

		if ( inner != copy.a ) {

			int32_t truth = make_truth ( state, inner );

			return copy.op == op_kind::NE ? truth : negate ( state, truth );

		}

	}

	int32_t a = substitute ( state, env, copy.a, depth + 1 );
	int32_t b = substitute ( state, env, copy.b, depth + 1 );
	int32_t c = substitute ( state, env, copy.c, depth + 1 );
	bool changed = a != copy.a || b != copy.b || c != copy.c;
	base::list < int32_t > args;

	for ( int32_t i = 0; i < copy.count; i++ ) {

		int32_t argument = state.arguments [ static_cast < size_t > ( copy.first + i ) ];
		int32_t fixed = substitute ( state, env, argument, depth + 1 );

		changed = changed || fixed != argument;
		args.push ( fixed );

	}

	if ( !changed )
		return node;

	if ( copy.kind == node_kind::COMPARE && b >= 0 && state.nodes [ static_cast < size_t > ( b ) ].kind == node_kind::NULL_REF && a >= 0 && state.nodes [ static_cast < size_t > ( a ) ].kind == node_kind::AS )
		return make_compare ( state, copy.op, a, b, false );

	int32_t made = add_node ( state, copy.kind );

	copy.a = a;
	copy.b = b;
	copy.c = c;
	copy.first = state.arguments.count ( );

	for ( int32_t value : args )
		state.arguments.push ( value );

	state.nodes [ static_cast < size_t > ( made ) ] = copy;

	return made;

}

bool decompiler::managed::exception_value ( const method_state& state, int32_t node, uint32_t& token ) {

	token = 0;

	for ( int32_t guard = 0; node >= 0 && guard < 4; guard++ ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

		if ( item.kind == node_kind::CATCH_VALUE )
			return true;

		if ( item.kind != node_kind::AS && item.kind != node_kind::CAST )
			return false;

		token = item.token;
		node = item.a;

	}

	return false;

}

int32_t decompiler::managed::filter_value ( method_state& state, int32_t block, int32_t scope, int32_t& variable, filter_scope_env env, int32_t depth ) {

	if ( block < 0 || depth > 32 )
		return -1;

	const il_block item = state.blocks [ static_cast < size_t > ( block ) ];

	if ( !scope_within ( state, item.scope, scope ) || !item.simulated )
		return -1;

	for ( const il_step& step : item.steps ) {

		if ( step.kind != step_kind::STORE || step.target < 0 )
			return -1;

		const il_node target = state.nodes [ static_cast < size_t > ( step.target ) ];
		int32_t value = substitute ( state, env, step.value, 0 );
		uint32_t token = 0;

		if ( target.kind == node_kind::SLOT || target.kind == node_kind::TEMP ) {

			env.kinds.push ( static_cast < int32_t > ( target.kind ) );
			env.indexes.push ( target.value );
			env.values.push ( value );

			continue;

		}

		if ( target.kind == node_kind::LOCAL && exception_value ( state, value, token ) && ( variable < 0 || variable == target.value ) ) {

			variable = static_cast < int32_t > ( target.value );

			continue;

		}

		return -1;

	}

	switch ( item.exit ) {

		case exit_kind::END_FILTER:
			return substitute ( state, env, item.value, 0 );

		case exit_kind::JUMP:
		case exit_kind::FALL:
			return filter_value ( state, item.taken, scope, variable, env, depth + 1 );

		case exit_kind::BRANCH: {

			int32_t condition = substitute ( state, env, item.condition, 0 );
			int32_t yes = filter_value ( state, item.taken, scope, variable, env, depth + 1 );
			int32_t no = filter_value ( state, item.fall, scope, variable, env, depth + 1 );

			if ( condition < 0 || yes < 0 || no < 0 )
				return -1;

			return make_ternary ( state, condition, make_truth ( state, yes ), make_truth ( state, no ) );

		}

		default:
			return -1;

	}

}

void decompiler::managed::rename_exception ( method_state& state, int32_t node, uint32_t type, int32_t depth ) {

	if ( node < 0 || depth > 64 )
		return;

	il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( ( item.kind == node_kind::AS || item.kind == node_kind::CAST ) && item.token == type && item.a >= 0 && state.nodes [ static_cast < size_t > ( item.a ) ].kind == node_kind::CATCH_VALUE ) {

		item.kind = node_kind::CATCH_VALUE;
		item.a = -1;

		return;

	}

	int32_t a = item.a;
	int32_t b = item.b;
	int32_t c = item.c;
	int32_t first = item.first;
	int32_t count = item.count;

	rename_exception ( state, a, type, depth + 1 );
	rename_exception ( state, b, type, depth + 1 );
	rename_exception ( state, c, type, depth + 1 );

	for ( int32_t i = 0; i < count; i++ )
		rename_exception ( state, state.arguments [ static_cast < size_t > ( first + i ) ], type, depth + 1 );

}

int32_t decompiler::managed::build_filter ( method_state& state, int32_t scope, int32_t& variable, uint32_t& type ) {

	filter_scope_env env;
	int32_t entry = state.scopes [ static_cast < size_t > ( scope ) ].entry;
	int32_t value = filter_value ( state, entry, scope, variable, env, 0 );

	type = 0;

	if ( value < 0 )
		return -1;

	const il_node& top = state.nodes [ static_cast < size_t > ( value ) ];

	if ( top.kind == node_kind::AND_ALSO && top.a >= 0 ) {

		const il_node& test = state.nodes [ static_cast < size_t > ( top.a ) ];
		uint32_t token = 0;

		int32_t rest = top.b;

		if ( test.kind == node_kind::IS && exception_value ( state, test.a, token ) ) {

			type = test.token;
			rename_exception ( state, rest, type, 0 );

			return rest;

		}

		if ( test.kind == node_kind::COMPARE && test.op == op_kind::NE && test.b >= 0 && state.nodes [ static_cast < size_t > ( test.b ) ].kind == node_kind::NULL_REF && exception_value ( state, test.a, token ) && token ) {

			type = token;
			rename_exception ( state, rest, type, 0 );

			return rest;

		}

	}

	return value;

}
