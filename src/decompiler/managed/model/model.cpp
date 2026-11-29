#include "decompiler/managed/model/model.h"

int32_t decompiler::managed::add_node ( method_state& state, node_kind kind ) {

	il_node& item = state.nodes.emplace ( );

	item.kind = kind;

	return state.nodes.count ( ) - 1;

}

int32_t decompiler::managed::add_constant ( method_state& state, int64_t value, value_kind kind ) {

	node_kind shape = node_kind::INT;

	if ( kind == value_kind::INT64 || kind == value_kind::UINT64 )
		shape = node_kind::LONG;
	else if ( kind == value_kind::BOOL )
		shape = node_kind::BOOL;
	else if ( kind == value_kind::CHAR )
		shape = node_kind::CHAR;

	int32_t index = add_node ( state, shape );
	il_node& item = state.nodes [ static_cast < size_t > ( index ) ];

	item.value = value;
	item.type = kind_type ( kind );

	return index;

}

int32_t decompiler::managed::add_list ( method_state& state ) {

	state.lists.emplace ( );

	return state.lists.count ( ) - 1;

}

int32_t decompiler::managed::add_statement ( method_state& state, statement_kind kind ) {

	cs_statement& item = state.statements.emplace ( );

	item.kind = kind;

	return state.statements.count ( ) - 1;

}

void decompiler::managed::append ( method_state& state, int32_t list, int32_t statement ) {

	if ( list >= 0 && statement >= 0 )
		state.lists [ static_cast < size_t > ( list ) ].items.push ( statement );

}

decompiler::managed::sig_type decompiler::managed::kind_type ( value_kind kind ) {

	sig_type made;

	made.kind = kind;

	return made;

}

bool decompiler::managed::is_constant ( const il_node& item ) {

	switch ( item.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
		case node_kind::REAL:
		case node_kind::FLOAT:
		case node_kind::STRING:
		case node_kind::NULL_REF:
		case node_kind::BOOL:
		case node_kind::CHAR:
			return true;

		default:
			return false;

	}

}

bool decompiler::managed::is_reference ( value_kind kind ) {

	return kind == value_kind::STRING || kind == value_kind::OBJECT || kind == value_kind::CLASS || kind == value_kind::ARRAY || kind == value_kind::NULL_VALUE;

}

bool decompiler::managed::is_integer ( value_kind kind ) {

	return kind >= value_kind::CHAR && kind <= value_kind::UINT64;

}

bool decompiler::managed::same_node ( const method_state& state, int32_t a, int32_t b ) {

	if ( a == b )
		return true;

	if ( a < 0 || b < 0 )
		return false;

	const il_node& left = state.nodes [ static_cast < size_t > ( a ) ];
	const il_node& right = state.nodes [ static_cast < size_t > ( b ) ];

	if ( left.kind != right.kind )
		return false;

	switch ( left.kind ) {

		case node_kind::SELF:
		case node_kind::BASE:
		case node_kind::CATCH_VALUE:
			return true;

		case node_kind::ARG:
		case node_kind::LOCAL:
		case node_kind::SLOT:
		case node_kind::TEMP:
		case node_kind::CAPTURED:
		case node_kind::INT:
		case node_kind::LONG:
		case node_kind::BOOL:
		case node_kind::CHAR:
			return left.value == right.value;

		case node_kind::FIELD:
			return left.token == right.token && same_node ( state, left.a, right.a );

		case node_kind::STATIC_FIELD:
			return left.token == right.token;

		case node_kind::ELEMENT:
			return same_node ( state, left.a, right.a ) && same_node ( state, left.b, right.b );

		case node_kind::DEREF:
		case node_kind::ADDRESS:
			return same_node ( state, left.a, right.a );

		default:
			return false;

	}

}

bool decompiler::managed::uses_node ( const method_state& state, int32_t tree, int32_t wanted ) {

	if ( tree < 0 )
		return false;

	if ( tree == wanted )
		return true;

	const il_node& item = state.nodes [ static_cast < size_t > ( tree ) ];

	if ( uses_node ( state, item.a, wanted ) || uses_node ( state, item.b, wanted ) || uses_node ( state, item.c, wanted ) )
		return true;

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( uses_node ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], wanted ) )
			return true;

	}

	return false;

}

bool decompiler::managed::pure_node ( const method_state& state, int32_t index ) {

	if ( index < 0 )
		return true;

	const il_node& item = state.nodes [ static_cast < size_t > ( index ) ];

	if ( is_constant ( item ) )
		return true;

	switch ( item.kind ) {

		case node_kind::SELF:
		case node_kind::BASE:
		case node_kind::ARG:
		case node_kind::LOCAL:
		case node_kind::SLOT:
		case node_kind::TEMP:
		case node_kind::CATCH_VALUE:
		case node_kind::FUNCTION:
		case node_kind::TYPE_OF:
		case node_kind::TOKEN:
		case node_kind::SIZE_OF:
		case node_kind::DEFAULT:
			return true;

		case node_kind::ADDRESS:
		case node_kind::BOX:
		case node_kind::LOGIC_NOT:
			return pure_node ( state, item.a );

		default:
			return false;

	}

}
