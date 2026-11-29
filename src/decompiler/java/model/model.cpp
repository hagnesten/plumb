#include "decompiler/java/model/model.h"

decompiler::java::method_state::~method_state ( ) {

	for ( method_state* child : children )
		delete child;

	children.clear ( );

}

int32_t decompiler::java::add_text ( method_state& state, const wchar_t* text, int32_t length ) {

	int32_t offset = state.names.count ( );

	for ( int32_t i = 0; text && ( length < 0 ? text [ i ] != 0 : i < length ); i++ )
		state.names.push ( text [ i ] );

	state.names.push ( 0 );

	return offset;

}

const wchar_t* decompiler::java::text_at ( const method_state& state, int32_t offset ) {

	if ( offset < 0 || offset >= state.names.count ( ) )
		return L"";

	return state.names.data ( ) + offset;

}

bool decompiler::java::same_text_at ( const method_state& state, int32_t a, int32_t b ) {

	if ( a == b )
		return true;

	if ( a < 0 || b < 0 )
		return false;

	const wchar_t* x = text_at ( state, a );
	const wchar_t* y = text_at ( state, b );

	while ( *x && *x == *y ) {

		x++;
		y++;

	}

	return *x == *y;

}

bool decompiler::java::text_is ( const method_state& state, int32_t offset, const wchar_t* text ) {

	if ( offset < 0 )
		return false;

	const wchar_t* x = text_at ( state, offset );

	while ( *x && *x == *text ) {

		x++;
		text++;

	}

	return *x == *text;

}

decompiler::java::node& decompiler::java::node_at ( method_state& state, int32_t index ) {

	return state.nodes [ static_cast < size_t > ( index ) ];

}

const decompiler::java::node& decompiler::java::node_at ( const method_state& state, int32_t index ) {

	return state.nodes [ static_cast < size_t > ( index ) ];

}

decompiler::java::block& decompiler::java::block_at ( method_state& state, int32_t index ) {

	return state.blocks [ static_cast < size_t > ( index ) ];

}

const decompiler::java::block& decompiler::java::block_at ( const method_state& state, int32_t index ) {

	return state.blocks [ static_cast < size_t > ( index ) ];

}

int32_t decompiler::java::add_node ( method_state& state, node_kind kind ) {

	node& made = state.nodes.emplace ( );

	made.kind = kind;

	return state.nodes.count ( ) - 1;

}

int32_t decompiler::java::add_int ( method_state& state, int64_t value, type_kind kind ) {

	int32_t made = add_node ( state, kind == type_kind::LONG ? node_kind::LONG : node_kind::INT );

	node_at ( state, made ).value = value;
	node_at ( state, made ).type = kind_type ( kind );

	return made;

}

int32_t decompiler::java::add_binary ( method_state& state, op_kind op, int32_t a, int32_t b, java_type type ) {

	int32_t made = add_node ( state, node_kind::BINARY );
	node& item = node_at ( state, made );

	item.op = op;
	item.a = a;
	item.b = b;
	item.type = type;

	return made;

}

int32_t decompiler::java::add_storage ( method_state& state, int32_t storage, java_type type ) {

	int32_t made = add_node ( state, node_kind::STORAGE );

	node_at ( state, made ).value = storage;
	node_at ( state, made ).type = type;

	return made;

}

int32_t decompiler::java::copy_node ( method_state& state, int32_t index ) {

	node held = node_at ( state, index );

	state.nodes.push ( held );

	return state.nodes.count ( ) - 1;

}

int32_t decompiler::java::add_list ( method_state& state ) {

	state.lists.emplace ( );

	return state.lists.count ( ) - 1;

}

int32_t decompiler::java::add_statement ( method_state& state, statement_kind kind ) {

	statement& made = state.statements.emplace ( );

	made.kind = kind;

	return state.statements.count ( ) - 1;

}

void decompiler::java::append ( method_state& state, int32_t list, int32_t item ) {

	state.lists [ static_cast < size_t > ( list ) ].items.push ( item );

}

decompiler::java::java_type decompiler::java::kind_type ( type_kind kind ) {

	java_type made;

	made.kind = kind;

	return made;

}

decompiler::java::java_type decompiler::java::object_type ( method_state& state, const wchar_t* name ) {

	java_type made;

	made.kind = type_kind::OBJECT;
	made.name = add_text ( state, name );

	return made;

}

bool decompiler::java::is_constant ( const node& item ) {

	switch ( item.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
		case node_kind::FLOAT:
		case node_kind::DOUBLE:
		case node_kind::STRING:
		case node_kind::CLASS_LITERAL:
		case node_kind::NULL_REF:
			return true;

		default:
			return false;

	}

}

bool decompiler::java::is_reference ( const java_type& type ) {

	return type.dims > 0 || type.kind == type_kind::OBJECT || type.kind == type_kind::NULL_TYPE;

}

bool decompiler::java::is_integral ( const java_type& type ) {

	if ( type.dims )
		return false;

	switch ( type.kind ) {

		case type_kind::BOOLEAN:
		case type_kind::BYTE:
		case type_kind::CHAR:
		case type_kind::SHORT:
		case type_kind::INT:
			return true;

		default:
			return false;

	}

}

bool decompiler::java::is_wide ( const java_type& type ) {

	return !type.dims && ( type.kind == type_kind::LONG || type.kind == type_kind::DOUBLE );

}

bool decompiler::java::same_type ( const method_state& state, const java_type& a, const java_type& b ) {

	if ( a.kind != b.kind || a.dims != b.dims )
		return false;

	if ( a.kind != type_kind::OBJECT )
		return true;

	return same_text_at ( state, a.name, b.name );

}

bool decompiler::java::same_list ( const method_state& state, const base::list < int32_t >& a, const base::list < int32_t >& b, bool storage ) {

	if ( a.count ( ) != b.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.count ( ); i++ ) {

		if ( !same_node ( state, a [ static_cast < size_t > ( i ) ], b [ static_cast < size_t > ( i ) ], storage ) )
			return false;

	}

	return true;

}

bool decompiler::java::same_step ( const method_state& state, const step& a, const step& b, bool storage ) {

	return a.kind == b.kind && same_node ( state, a.target, b.target, storage ) && same_node ( state, a.value, b.value, storage );

}

bool decompiler::java::same_node ( const method_state& state, int32_t a, int32_t b, bool storage ) {

	if ( a == b )
		return true;

	if ( a < 0 || b < 0 )
		return false;

	const node& x = node_at ( state, a );
	const node& y = node_at ( state, b );

	if ( x.kind != y.kind || x.op != y.op || x.call != y.call || ( x.count != y.count && x.kind != node_kind::ARRAY_LITERAL && x.kind != node_kind::CONCAT ) || ( x.flags & ~node_spilled ) != ( y.flags & ~node_spilled ) )
		return false;

	auto children = [ & ] ( ) {

		return same_node ( state, x.a, y.a, storage ) && same_node ( state, x.b, y.b, storage ) && same_node ( state, x.c, y.c, storage );

	};

	auto members = [ & ] ( ) {

		return same_text_at ( state, x.member.owner, y.member.owner ) && same_text_at ( state, x.member.name, y.member.name ) && x.member.param_count == y.member.param_count;

	};

	auto arguments = [ & ] ( ) {

		for ( int32_t i = 0; i < x.count; i++ ) {

			if ( !same_node ( state, state.arguments [ static_cast < size_t > ( x.first + i ) ], state.arguments [ static_cast < size_t > ( y.first + i ) ], storage ) )
				return false;

		}

		return true;

	};

	switch ( x.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
			return x.value == y.value;

		case node_kind::FLOAT:
		case node_kind::DOUBLE:
			return __builtin_bit_cast ( uint64_t, x.real ) == __builtin_bit_cast ( uint64_t, y.real );

		case node_kind::STRING:
			return same_text_at ( state, x.text, y.text );

		case node_kind::CLASS_LITERAL:
		case node_kind::CAST:
		case node_kind::UNINIT:
			return same_type ( state, x.type, y.type ) && children ( );

		case node_kind::INSTANCE_OF:
			return same_type ( state, x.member.type, y.member.type ) && children ( );

		case node_kind::NULL_REF:
		case node_kind::SELF:
		case node_kind::CAUGHT:
			return true;

		case node_kind::STORAGE:

			if ( storage )
				return x.value == y.value;

			return x.variable >= 0 || y.variable >= 0 ? x.variable == y.variable : x.value == y.value;

		case node_kind::FIELD:
		case node_kind::STATIC_FIELD:
			return members ( ) && children ( );

		case node_kind::UNARY:
		case node_kind::BINARY:
		case node_kind::COMPARE:
		case node_kind::LOGIC_NOT:
		case node_kind::AND_ALSO:
		case node_kind::OR_ELSE:
		case node_kind::ELEMENT:
		case node_kind::LENGTH:
		case node_kind::TERNARY:
		case node_kind::ASSIGN:
		case node_kind::INCREMENT:
			return children ( );

		case node_kind::NEW_ARRAY:
			return same_type ( state, x.type, y.type ) && children ( ) && arguments ( );

		case node_kind::ARRAY_LITERAL:
		case node_kind::CONCAT:

			if ( !same_type ( state, x.type, y.type ) || x.first < 0 || y.first < 0 || x.first >= state.groups.count ( ) || y.first >= state.groups.count ( ) )
				return false;

			return same_list ( state, state.groups [ static_cast < size_t > ( x.first ) ], state.groups [ static_cast < size_t > ( y.first ) ], storage );

		case node_kind::CALL:
		case node_kind::NEW_OBJECT:
		case node_kind::LAMBDA:
		case node_kind::METHOD_REFERENCE:
		case node_kind::DYNAMIC:
			return members ( ) && same_text_at ( state, x.text, y.text ) && children ( ) && arguments ( );

		default:
			return false;

	}

}

bool decompiler::java::uses_variable ( const method_state& state, int32_t tree, int32_t variable ) {

	return count_variable ( state, tree, variable ) > 0;

}

int32_t decompiler::java::count_variable ( const method_state& state, int32_t tree, int32_t variable ) {

	if ( tree < 0 )
		return 0;

	const node& item = node_at ( state, tree );

	if ( item.kind == node_kind::STORAGE )
		return item.variable == variable ? 1 : 0;

	int32_t total = count_variable ( state, item.a, variable ) + count_variable ( state, item.b, variable ) + count_variable ( state, item.c, variable );

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] )
				total += count_variable ( state, part, variable );

		}

		return total;

	}

	for ( int32_t i = 0; i < item.count; i++ )
		total += count_variable ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], variable );

	return total;

}

bool decompiler::java::has_effects ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return false;

	const node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::CALL:
		case node_kind::NEW_OBJECT:
		case node_kind::ASSIGN:
		case node_kind::INCREMENT:
		case node_kind::DYNAMIC:
		case node_kind::UNINIT:
			return true;

		default:
			break;

	}

	if ( has_effects ( state, item.a ) || has_effects ( state, item.b ) || has_effects ( state, item.c ) )
		return true;

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

				if ( has_effects ( state, part ) )
					return true;

			}

		}

		return false;

	}

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( has_effects ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ] ) )
			return true;

	}

	return false;

}

bool decompiler::java::reads_memory ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return false;

	const node& item = node_at ( state, tree );

	switch ( item.kind ) {

		case node_kind::FIELD:
		case node_kind::STATIC_FIELD:
		case node_kind::ELEMENT:
		case node_kind::LENGTH:
			return true;

		default:
			break;

	}

	if ( reads_memory ( state, item.a ) || reads_memory ( state, item.b ) || reads_memory ( state, item.c ) )
		return true;

	if ( item.kind == node_kind::ARRAY_LITERAL || item.kind == node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

				if ( reads_memory ( state, part ) )
					return true;

			}

		}

		return false;

	}

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( reads_memory ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ] ) )
			return true;

	}

	return false;

}

bool decompiler::java::is_stable ( const method_state& state, int32_t tree ) {

	if ( tree < 0 )
		return true;

	const node& item = node_at ( state, tree );

	if ( is_constant ( item ) || item.kind == node_kind::SELF || item.kind == node_kind::UNINIT || item.kind == node_kind::CAUGHT )
		return true;

	return false;

}

bool decompiler::java::is_comparison ( op_kind op ) {

	return op == op_kind::EQ || op == op_kind::NE || op == op_kind::LT || op == op_kind::LE || op == op_kind::GT || op == op_kind::GE;

}

decompiler::java::op_kind decompiler::java::flip_comparison ( op_kind op ) {

	switch ( op ) {

		case op_kind::EQ:
			return op_kind::NE;

		case op_kind::NE:
			return op_kind::EQ;

		case op_kind::LT:
			return op_kind::GE;

		case op_kind::GE:
			return op_kind::LT;

		case op_kind::GT:
			return op_kind::LE;

		case op_kind::LE:
			return op_kind::GT;

		default:
			return op;

	}

}

decompiler::java::op_kind decompiler::java::swap_comparison ( op_kind op ) {

	switch ( op ) {

		case op_kind::LT:
			return op_kind::GT;

		case op_kind::GT:
			return op_kind::LT;

		case op_kind::LE:
			return op_kind::GE;

		case op_kind::GE:
			return op_kind::LE;

		default:
			return op;

	}

}
