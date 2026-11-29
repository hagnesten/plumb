#include "decompiler/managed/walk/walk.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/types/types.h"

void decompiler::managed::child_lists ( const method_state& state, int32_t statement, base::list < int32_t >& out ) {

	out.clear ( );

	if ( statement < 0 )
		return;

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	if ( item.body >= 0 )
		out.push ( item.body );

	if ( item.other >= 0 )
		out.push ( item.other );

	for ( int32_t s = 0; s < item.section_count; s++ )
		out.push ( state.sections [ static_cast < size_t > ( item.first_section + s ) ].body );

	for ( int32_t c = 0; c < item.catch_count; c++ )
		out.push ( state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body );

}

void decompiler::managed::statement_roots ( const method_state& state, int32_t statement, base::list < int32_t >& out ) {

	out.clear ( );

	if ( statement < 0 )
		return;

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	switch ( item.kind ) {

		case statement_kind::STEP:
			out.push ( item.step.target );
			out.push ( item.step.value );
			break;

		case statement_kind::FOREACH:
		case statement_kind::USING:
			out.push ( item.condition );
			out.push ( item.step.target );
			break;

		default:
			out.push ( item.condition );
			break;

	}

	for ( int32_t c = 0; c < item.catch_count; c++ )
		out.push ( state.catches [ static_cast < size_t > ( item.first_catch + c ) ].filter );

}

int32_t decompiler::managed::node_count ( const method_state& state, int32_t node, node_kind kind, int64_t index, int32_t depth ) {

	if ( node < 0 || depth > 200 )
		return 0;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];
	int32_t total = item.kind == kind && ( index < 0 || item.value == index ) ? 1 : 0;

	total += node_count ( state, item.a, kind, index, depth + 1 );
	total += node_count ( state, item.b, kind, index, depth + 1 );
	total += node_count ( state, item.c, kind, index, depth + 1 );

	for ( int32_t i = 0; i < item.count; i++ )
		total += node_count ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], kind, index, depth + 1 );

	return total;

}

int32_t decompiler::managed::statement_count ( const method_state& state, int32_t statement, node_kind kind, int64_t index ) {

	if ( statement < 0 )
		return 0;

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];
	base::list < int32_t > roots;
	base::list < int32_t > lists;
	int32_t total = 0;

	statement_roots ( state, statement, roots );

	for ( int32_t root : roots )
		total += node_count ( state, root, kind, index, 0 );

	if ( item.kind == statement_kind::FOR ) {

		total += statement_count ( state, item.init, kind, index );
		total += statement_count ( state, item.next, kind, index );

	}

	for ( int32_t c = 0; c < item.catch_count; c++ ) {

		const cs_catch& part = state.catches [ static_cast < size_t > ( item.first_catch + c ) ];

		if ( kind == node_kind::LOCAL && part.variable >= 0 && part.variable == index )
			total++;

	}

	child_lists ( state, statement, lists );

	for ( int32_t list : lists )
		total += list_count ( state, list, kind, index );

	return total;

}

int32_t decompiler::managed::list_count ( const method_state& state, int32_t list, node_kind kind, int64_t index ) {

	if ( list < 0 )
		return 0;

	int32_t total = 0;

	for ( int32_t statement : state.lists [ static_cast < size_t > ( list ) ].items )
		total += statement_count ( state, statement, kind, index );

	return total;

}

int32_t decompiler::managed::store_count ( const method_state& state, int32_t list, node_kind kind, int64_t index ) {

	if ( list < 0 )
		return 0;

	int32_t total = 0;
	base::list < int32_t > lists;

	for ( int32_t statement : state.lists [ static_cast < size_t > ( list ) ].items ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

		if ( is_store_to ( state, statement, kind, index ) )
			total++;

		if ( item.kind == statement_kind::FOR ) {

			total += is_store_to ( state, item.init, kind, index ) ? 1 : 0;
			total += is_store_to ( state, item.next, kind, index ) ? 1 : 0;

		}

		if ( ( item.kind == statement_kind::FOREACH || item.kind == statement_kind::USING ) && is_variable ( state, item.step.target, kind, index ) )
			total++;

		child_lists ( state, statement, lists );

		for ( int32_t inner : lists )
			total += store_count ( state, inner, kind, index );

	}

	return total;

}

bool decompiler::managed::is_store_to ( const method_state& state, int32_t statement, node_kind kind, int64_t index ) {

	if ( statement < 0 )
		return false;

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	return item.kind == statement_kind::STEP && item.step.kind == step_kind::STORE && is_variable ( state, item.step.target, kind, index );

}

bool decompiler::managed::is_variable ( const method_state& state, int32_t node, node_kind kind, int64_t index ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	return item.kind == kind && item.value == index;

}

int32_t decompiler::managed::last_real ( const method_state& state, int32_t list ) {

	if ( list < 0 )
		return -1;

	const base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		if ( !hidden_label ( state, items [ static_cast < size_t > ( i ) ] ) )
			return items [ static_cast < size_t > ( i ) ];

	}

	return -1;

}

int32_t decompiler::managed::first_real ( const method_state& state, int32_t list ) {

	if ( list < 0 )
		return -1;

	for ( int32_t item : state.lists [ static_cast < size_t > ( list ) ].items ) {

		if ( !hidden_label ( state, item ) )
			return item;

	}

	return -1;

}

int32_t decompiler::managed::next_real ( const method_state& state, int32_t list, int32_t position ) {

	const base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	for ( int32_t i = position + 1; i < items.count ( ); i++ ) {

		if ( !hidden_label ( state, items [ static_cast < size_t > ( i ) ] ) )
			return i;

	}

	return -1;

}

void decompiler::managed::remove_item ( method_state& state, int32_t list, int32_t statement ) {

	if ( list < 0 )
		return;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		if ( items [ static_cast < size_t > ( i ) ] == statement ) {

			items.remove_at ( static_cast < size_t > ( i ) );

			return;

		}

	}

}

bool decompiler::managed::call_named ( const method_state& state, int32_t node, const char* name, int32_t count ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	return item.kind == node_kind::CALL && same_text_utf8 ( item.member.name, name ) && ( count < 0 || item.count == count );

}

int32_t decompiler::managed::call_receiver ( const method_state& state, int32_t node ) {

	if ( node < 0 )
		return -1;

	int32_t receiver = state.nodes [ static_cast < size_t > ( node ) ].a;

	for ( int32_t guard = 0; receiver >= 0 && guard < 4; guard++ ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( receiver ) ];

		if ( item.kind != node_kind::ADDRESS && item.kind != node_kind::BOX && item.kind != node_kind::CAST )
			break;

		receiver = item.a;

	}

	return receiver;

}

bool decompiler::managed::pure_tree ( const method_state& state, int32_t node, int32_t depth ) {

	if ( node < 0 )
		return true;

	if ( depth > 100 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	switch ( item.kind ) {

		case node_kind::CALL:
		case node_kind::NEW_OBJECT:
		case node_kind::NEW_ARRAY:
		case node_kind::AWAIT:
		case node_kind::CALL_INDIRECT:
		case node_kind::INTRINSIC:
		case node_kind::STACK_ALLOC:
			return false;

		default:
			break;

	}

	if ( !pure_tree ( state, item.a, depth + 1 ) || !pure_tree ( state, item.b, depth + 1 ) || !pure_tree ( state, item.c, depth + 1 ) )
		return false;

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( !pure_tree ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], depth + 1 ) )
			return false;

	}

	return true;

}

void decompiler::managed::replace_node ( method_state& state, int32_t tree, int32_t from, int32_t to, int32_t depth ) {

	if ( tree < 0 || depth > 200 )
		return;

	il_node& item = state.nodes [ static_cast < size_t > ( tree ) ];

	if ( item.a == from )
		item.a = to;
	else
		replace_node ( state, item.a, from, to, depth + 1 );

	if ( item.b == from )
		state.nodes [ static_cast < size_t > ( tree ) ].b = to;
	else
		replace_node ( state, state.nodes [ static_cast < size_t > ( tree ) ].b, from, to, depth + 1 );

	if ( state.nodes [ static_cast < size_t > ( tree ) ].c == from )
		state.nodes [ static_cast < size_t > ( tree ) ].c = to;
	else
		replace_node ( state, state.nodes [ static_cast < size_t > ( tree ) ].c, from, to, depth + 1 );

	const il_node& fixed = state.nodes [ static_cast < size_t > ( tree ) ];

	for ( int32_t i = 0; i < fixed.count; i++ ) {

		int32_t& argument = state.arguments [ static_cast < size_t > ( fixed.first + i ) ];

		if ( argument == from )
			argument = to;
		else
			replace_node ( state, argument, from, to, depth + 1 );

	}

}

int32_t decompiler::managed::find_variable ( const method_state& state, int32_t tree, node_kind kind, int64_t index, int32_t depth ) {

	if ( tree < 0 || depth > 200 )
		return -1;

	const il_node& item = state.nodes [ static_cast < size_t > ( tree ) ];

	if ( item.kind == kind && item.value == index )
		return tree;

	int32_t found = find_variable ( state, item.a, kind, index, depth + 1 );

	if ( found < 0 )
		found = find_variable ( state, item.b, kind, index, depth + 1 );

	if ( found < 0 )
		found = find_variable ( state, item.c, kind, index, depth + 1 );

	for ( int32_t i = 0; i < item.count && found < 0; i++ )
		found = find_variable ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], kind, index, depth + 1 );

	return found;

}

int32_t decompiler::managed::method_count ( const method_state& state, node_kind kind, int64_t index ) {

	return list_count ( state, state.body, kind, index );

}
