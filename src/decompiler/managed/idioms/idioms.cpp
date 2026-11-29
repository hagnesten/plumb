#include "decompiler/managed/idioms/idioms.h"
#include "decompiler/managed/walk/walk.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/structure/structure.h"
#include "decompiler/managed/types/types.h"
#include "loader/clr/references/references.h"
#include "loader/binary/binary.h"
#include "cil/decoder/decoder.h"

bool decompiler::managed::local_store_of ( const method_state& state, int32_t statement, int64_t& local, int32_t& value ) {

	if ( statement < 0 )
		return false;

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	if ( item.kind != statement_kind::STEP || item.step.kind != step_kind::STORE || item.step.target < 0 || item.step.value < 0 )
		return false;

	const il_node& target = state.nodes [ static_cast < size_t > ( item.step.target ) ];

	if ( target.kind != node_kind::LOCAL )
		return false;

	local = target.value;
	value = item.step.value;

	return true;

}

bool decompiler::managed::disposes ( const method_state& state, int32_t node, int64_t local ) {

	return call_named ( state, node, "Dispose", 0 ) && is_variable ( state, call_receiver ( state, node ), node_kind::LOCAL, local );

}

bool decompiler::managed::dispose_block ( const method_state& state, int32_t list, int64_t local ) {

	base::list < int32_t > items;

	real_items ( state, list, items );

	auto null_test = [ & ] ( int32_t condition, int64_t variable ) {

		if ( condition < 0 )
			return false;

		const il_node& test = state.nodes [ static_cast < size_t > ( condition ) ];

		return test.kind == node_kind::COMPARE && test.op == op_kind::NE && is_variable ( state, test.a, node_kind::LOCAL, variable ) && test.b >= 0 && state.nodes [ static_cast < size_t > ( test.b ) ].kind == node_kind::NULL_REF;

	};

	auto guarded = [ & ] ( int32_t statement, int64_t variable ) {

		const cs_statement& test = state.statements [ static_cast < size_t > ( statement ) ];
		int32_t only = -1;

		return test.kind == statement_kind::IF && test.other < 0 && null_test ( test.condition, variable ) && only_statement ( state, test.body, statement_kind::STEP, only ) && state.statements [ static_cast < size_t > ( only ) ].step.kind == step_kind::EXPRESSION && disposes ( state, state.statements [ static_cast < size_t > ( only ) ].step.value, variable );

	};

	if ( items.count ( ) == 1 ) {

		const cs_statement& only = state.statements [ static_cast < size_t > ( items [ 0 ] ) ];

		if ( only.kind == statement_kind::STEP && only.step.kind == step_kind::EXPRESSION && disposes ( state, only.step.value, local ) )
			return true;

		return guarded ( items [ 0 ], local );

	}

	if ( items.count ( ) == 2 ) {

		int64_t cast = -1;
		int32_t value = -1;

		if ( !local_store_of ( state, items [ 0 ], cast, value ) || cast == local )
			return false;

		const il_node& test = state.nodes [ static_cast < size_t > ( value ) ];

		if ( test.kind != node_kind::AS || !is_variable ( state, test.a, node_kind::LOCAL, local ) )
			return false;

		return guarded ( items [ 1 ], cast ) && method_count ( state, node_kind::LOCAL, cast ) == 3;

	}

	return false;

}

bool decompiler::managed::finally_only ( const method_state& state, int32_t statement ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	return item.kind == statement_kind::TRY && item.catch_count == 1 && state.catches [ static_cast < size_t > ( item.first_catch ) ].kind == scope_kind::FINALLY;

}

bool decompiler::managed::current_of ( const method_state& state, int32_t node, int64_t local ) {

	for ( int32_t guard = 0; node >= 0 && guard < 4; guard++ ) {

		const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

		if ( item.kind != node_kind::CAST && item.kind != node_kind::CONVERT && item.kind != node_kind::BOX )
			break;

		node = item.a;

	}

	return call_named ( state, node, "get_Current", 0 ) && is_variable ( state, call_receiver ( state, node ), node_kind::LOCAL, local );

}

bool decompiler::managed::match_foreach_enumerator ( method_state& state, int32_t list, int32_t index ) {

	int32_t first = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	int64_t enumerator = -1;
	int32_t source = -1;

	if ( !local_store_of ( state, first, enumerator, source ) || !call_named ( state, source, "GetEnumerator", 0 ) )
		return false;

	int32_t collection = call_receiver ( state, source );
	int32_t next_at = next_real ( state, list, index );

	if ( collection < 0 || next_at < 0 )
		return false;

	int32_t second = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( next_at ) ];
	const cs_statement& guard = state.statements [ static_cast < size_t > ( second ) ];
	int32_t loop = -1;
	int32_t cleanup = -1;

	if ( guard.kind == statement_kind::TRY ) {

		if ( !finally_only ( state, second ) )
			return false;

		cleanup = state.catches [ static_cast < size_t > ( guard.first_catch ) ].body;

		if ( !dispose_block ( state, cleanup, enumerator ) || !only_statement ( state, guard.body, statement_kind::WHILE, loop ) )
			return false;

	} else if ( guard.kind == statement_kind::WHILE )
		loop = second;
	else
		return false;

	const cs_statement& walk = state.statements [ static_cast < size_t > ( loop ) ];

	if ( walk.condition < 0 || !call_named ( state, walk.condition, "MoveNext", 0 ) || !is_variable ( state, call_receiver ( state, walk.condition ), node_kind::LOCAL, enumerator ) )
		return false;

	int32_t head = first_real ( state, walk.body );
	int64_t variable = -1;
	int32_t current = -1;

	if ( head < 0 || !local_store_of ( state, head, variable, current ) || !current_of ( state, current, enumerator ) || variable == enumerator )
		return false;

	int32_t expected = 3 + ( cleanup >= 0 ? list_count ( state, cleanup, node_kind::LOCAL, enumerator ) : 0 );

	if ( method_count ( state, node_kind::LOCAL, enumerator ) != expected )
		return false;

	if ( method_count ( state, node_kind::LOCAL, variable ) != list_count ( state, walk.body, node_kind::LOCAL, variable ) || store_count ( state, walk.body, node_kind::LOCAL, variable ) != 1 )
		return false;

	int32_t body = walk.body;
	int32_t target = state.statements [ static_cast < size_t > ( head ) ].step.target;
	uint64_t address = state.statements [ static_cast < size_t > ( first ) ].address;

	remove_item ( state, body, head );

	int32_t made = add_statement ( state, statement_kind::FOREACH );
	cs_statement& fixed = state.statements [ static_cast < size_t > ( made ) ];

	fixed.condition = collection;
	fixed.step.target = target;
	fixed.body = body;
	fixed.address = address;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	items [ static_cast < size_t > ( index ) ] = made;
	items.remove_at ( static_cast < size_t > ( next_at ) );

	return true;

}

bool decompiler::managed::match_foreach_array ( method_state& state, int32_t list, int32_t index ) {

	int32_t first = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	int64_t array = -1;
	int32_t source = -1;

	if ( !local_store_of ( state, first, array, source ) || array >= state.locals.count ( ) )
		return false;

	value_kind kind = state.locals [ static_cast < size_t > ( array ) ].kind;
	int32_t next_at = next_real ( state, list, index );

	if ( ( kind != value_kind::ARRAY && kind != value_kind::STRING ) || next_at < 0 )
		return false;

	int32_t second = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( next_at ) ];
	const cs_statement& loop = state.statements [ static_cast < size_t > ( second ) ];
	int64_t counter = -1;
	int32_t start = -1;

	if ( loop.kind != statement_kind::FOR || !local_store_of ( state, loop.init, counter, start ) || state.nodes [ static_cast < size_t > ( start ) ].kind != node_kind::INT || state.nodes [ static_cast < size_t > ( start ) ].value != 0 )
		return false;

	const il_node& test = state.nodes [ static_cast < size_t > ( loop.condition ) ];

	if ( test.kind != node_kind::COMPARE || test.op != op_kind::LT || !is_variable ( state, test.a, node_kind::LOCAL, counter ) )
		return false;

	int32_t bound = test.b;

	while ( bound >= 0 && state.nodes [ static_cast < size_t > ( bound ) ].kind == node_kind::CONVERT )
		bound = state.nodes [ static_cast < size_t > ( bound ) ].a;

	bool length = bound >= 0 && ( ( state.nodes [ static_cast < size_t > ( bound ) ].kind == node_kind::LENGTH && is_variable ( state, state.nodes [ static_cast < size_t > ( bound ) ].a, node_kind::LOCAL, array ) ) || ( call_named ( state, bound, "get_Length", 0 ) && is_variable ( state, call_receiver ( state, bound ), node_kind::LOCAL, array ) ) );
	int64_t stepped = -1;
	int32_t step_value = -1;

	if ( !length || !local_store_of ( state, loop.next, stepped, step_value ) || stepped != counter )
		return false;

	const il_node& step = state.nodes [ static_cast < size_t > ( step_value ) ];

	if ( step.kind != node_kind::BINARY || step.op != op_kind::ADD || !is_variable ( state, step.a, node_kind::LOCAL, counter ) || state.nodes [ static_cast < size_t > ( step.b ) ].kind != node_kind::INT || state.nodes [ static_cast < size_t > ( step.b ) ].value != 1 )
		return false;

	int32_t head = first_real ( state, loop.body );
	int64_t variable = -1;
	int32_t element = -1;

	if ( head < 0 || !local_store_of ( state, head, variable, element ) || variable == array || variable == counter )
		return false;

	int32_t read = element;

	while ( read >= 0 && ( state.nodes [ static_cast < size_t > ( read ) ].kind == node_kind::CAST || state.nodes [ static_cast < size_t > ( read ) ].kind == node_kind::CONVERT ) )
		read = state.nodes [ static_cast < size_t > ( read ) ].a;

	if ( read < 0 )
		return false;

	const il_node& load = state.nodes [ static_cast < size_t > ( read ) ];
	bool indexed = load.kind == node_kind::ELEMENT && is_variable ( state, load.a, node_kind::LOCAL, array ) && is_variable ( state, load.b, node_kind::LOCAL, counter );

	if ( !indexed && call_named ( state, read, "get_Chars", 1 ) && is_variable ( state, call_receiver ( state, read ), node_kind::LOCAL, array ) )
		indexed = is_variable ( state, state.arguments [ static_cast < size_t > ( load.first ) ], node_kind::LOCAL, counter );

	if ( !indexed || method_count ( state, node_kind::LOCAL, array ) != 3 || method_count ( state, node_kind::LOCAL, counter ) != 5 )
		return false;

	if ( method_count ( state, node_kind::LOCAL, variable ) != list_count ( state, loop.body, node_kind::LOCAL, variable ) || store_count ( state, loop.body, node_kind::LOCAL, variable ) != 1 )
		return false;

	int32_t body = loop.body;
	int32_t target = state.statements [ static_cast < size_t > ( head ) ].step.target;
	uint64_t address = state.statements [ static_cast < size_t > ( first ) ].address;

	remove_item ( state, body, head );

	int32_t made = add_statement ( state, statement_kind::FOREACH );
	cs_statement& fixed = state.statements [ static_cast < size_t > ( made ) ];

	fixed.condition = source;
	fixed.step.target = target;
	fixed.body = body;
	fixed.address = address;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	items [ static_cast < size_t > ( index ) ] = made;
	items.remove_at ( static_cast < size_t > ( next_at ) );

	return true;

}

bool decompiler::managed::match_using ( method_state& state, int32_t list, int32_t index ) {

	int32_t first = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	int64_t resource = -1;
	int32_t source = -1;
	int32_t next_at = next_real ( state, list, index );

	if ( !local_store_of ( state, first, resource, source ) || next_at < 0 || state.nodes [ static_cast < size_t > ( source ) ].kind == node_kind::NULL_REF )
		return false;

	int32_t second = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( next_at ) ];

	if ( !finally_only ( state, second ) )
		return false;

	const cs_statement& guard = state.statements [ static_cast < size_t > ( second ) ];
	int32_t cleanup = state.catches [ static_cast < size_t > ( guard.first_catch ) ].body;

	if ( !dispose_block ( state, cleanup, resource ) || store_count ( state, guard.body, node_kind::LOCAL, resource ) )
		return false;

	int32_t inside = list_count ( state, guard.body, node_kind::LOCAL, resource );

	if ( method_count ( state, node_kind::LOCAL, resource ) != 1 + inside + list_count ( state, cleanup, node_kind::LOCAL, resource ) )
		return false;

	int32_t body = guard.body;
	int32_t target = inside ? state.statements [ static_cast < size_t > ( first ) ].step.target : -1;
	uint64_t address = state.statements [ static_cast < size_t > ( first ) ].address;
	int32_t made = add_statement ( state, statement_kind::USING );
	cs_statement& fixed = state.statements [ static_cast < size_t > ( made ) ];

	fixed.condition = source;
	fixed.step.target = target;
	fixed.body = body;
	fixed.address = address;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	items [ static_cast < size_t > ( index ) ] = made;
	items.remove_at ( static_cast < size_t > ( next_at ) );

	return true;

}

bool decompiler::managed::match_lock ( method_state& state, int32_t list, int32_t index ) {

	int32_t first = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	int64_t target = -1;
	int32_t source = -1;

	if ( !local_store_of ( state, first, target, source ) )
		return false;

	auto monitor = [ & ] ( int32_t node, const char* name, int32_t count ) {

		return call_named ( state, node, name, count ) && state.nodes [ static_cast < size_t > ( node ) ].a < 0 && type_is ( *state.source, state.nodes [ static_cast < size_t > ( node ) ].member.owner, "System.Threading", "Monitor" );

	};

	auto expression = [ & ] ( int32_t statement ) {

		if ( statement < 0 )
			return -1;

		const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

		return item.kind == statement_kind::STEP && item.step.kind == step_kind::EXPRESSION ? item.step.value : -1;

	};

	int32_t second_at = next_real ( state, list, index );

	if ( second_at < 0 )
		return false;

	int32_t second = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( second_at ) ];
	int64_t taken = -1;
	int32_t flag = -1;
	bool modern = local_store_of ( state, second, taken, flag ) && state.nodes [ static_cast < size_t > ( flag ) ].kind == node_kind::BOOL && !state.nodes [ static_cast < size_t > ( flag ) ].value;
	int32_t third_at = modern ? next_real ( state, list, second_at ) : second_at;

	if ( third_at < 0 )
		return false;

	int32_t guard_statement = modern ? state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( third_at ) ] : -1;

	if ( !modern ) {

		int32_t enter = expression ( second );

		if ( !monitor ( enter, "Enter", 1 ) || !is_variable ( state, state.arguments [ static_cast < size_t > ( state.nodes [ static_cast < size_t > ( enter ) ].first ) ], node_kind::LOCAL, target ) )
			return false;

		third_at = next_real ( state, list, second_at );

		if ( third_at < 0 )
			return false;

		guard_statement = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( third_at ) ];

	}

	if ( !finally_only ( state, guard_statement ) )
		return false;

	const cs_statement& guard = state.statements [ static_cast < size_t > ( guard_statement ) ];
	int32_t cleanup = state.catches [ static_cast < size_t > ( guard.first_catch ) ].body;
	int32_t exit_statement = -1;

	if ( modern ) {

		int32_t test = -1;

		if ( !only_statement ( state, cleanup, statement_kind::IF, test ) || state.statements [ static_cast < size_t > ( test ) ].other >= 0 || !is_variable ( state, state.statements [ static_cast < size_t > ( test ) ].condition, node_kind::LOCAL, taken ) )
			return false;

		if ( !only_statement ( state, state.statements [ static_cast < size_t > ( test ) ].body, statement_kind::STEP, exit_statement ) )
			return false;

	} else if ( !only_statement ( state, cleanup, statement_kind::STEP, exit_statement ) )
		return false;

	int32_t exit_call = expression ( exit_statement );

	if ( !monitor ( exit_call, "Exit", 1 ) || !is_variable ( state, state.arguments [ static_cast < size_t > ( state.nodes [ static_cast < size_t > ( exit_call ) ].first ) ], node_kind::LOCAL, target ) )
		return false;

	int32_t enter_statement = -1;

	if ( modern ) {

		enter_statement = first_real ( state, guard.body );

		int32_t enter = expression ( enter_statement );

		if ( !monitor ( enter, "Enter", 2 ) )
			return false;

		const il_node& call = state.nodes [ static_cast < size_t > ( enter ) ];
		int32_t object = state.arguments [ static_cast < size_t > ( call.first ) ];
		int32_t pointer = state.arguments [ static_cast < size_t > ( call.first + 1 ) ];

		if ( !is_variable ( state, object, node_kind::LOCAL, target ) || state.nodes [ static_cast < size_t > ( pointer ) ].kind != node_kind::ADDRESS || !is_variable ( state, state.nodes [ static_cast < size_t > ( pointer ) ].a, node_kind::LOCAL, taken ) )
			return false;

		if ( method_count ( state, node_kind::LOCAL, taken ) != 3 )
			return false;

	}

	if ( method_count ( state, node_kind::LOCAL, target ) != 3 )
		return false;

	int32_t body = guard.body;
	uint64_t address = state.statements [ static_cast < size_t > ( first ) ].address;

	if ( enter_statement >= 0 )
		remove_item ( state, body, enter_statement );

	int32_t made = add_statement ( state, statement_kind::LOCK );
	cs_statement& fixed = state.statements [ static_cast < size_t > ( made ) ];

	fixed.condition = source;
	fixed.body = body;
	fixed.address = address;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	items [ static_cast < size_t > ( index ) ] = made;
	items.remove_at ( static_cast < size_t > ( third_at ) );

	if ( second_at != third_at )
		items.remove_at ( static_cast < size_t > ( second_at ) );

	return true;

}

bool decompiler::managed::arm_returns ( method_state& state, int32_t list, int64_t local, bool commit ) {

	int32_t last = last_real ( state, list );

	if ( last < 0 )
		return false;

	if ( is_store_to ( state, last, node_kind::LOCAL, local ) ) {

		if ( commit ) {

			cs_statement& item = state.statements [ static_cast < size_t > ( last ) ];

			item.step.kind = step_kind::RETURN;
			item.step.target = -1;

		}

		return true;

	}

	return ends_flow ( state, list );

}

bool decompiler::managed::sink_returns ( method_state& state, int32_t list, int32_t index ) {

	int32_t statement = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];
	base::list < int32_t > arms;

	if ( item.kind == statement_kind::USING || item.kind == statement_kind::LOCK )
		arms.push ( item.body );
	else if ( item.kind == statement_kind::TRY ) {

		arms.push ( item.body );

		for ( int32_t c = 0; c < item.catch_count; c++ ) {

			const cs_catch& part = state.catches [ static_cast < size_t > ( item.first_catch + c ) ];

			if ( part.kind == scope_kind::FAULT )
				return false;

			if ( part.kind != scope_kind::FINALLY )
				arms.push ( part.body );

		}

	} else
		return false;

	int32_t next_at = next_real ( state, list, index );

	if ( next_at < 0 )
		return false;

	int32_t follow = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( next_at ) ];
	const cs_statement& tail = state.statements [ static_cast < size_t > ( follow ) ];

	if ( tail.kind != statement_kind::STEP || tail.step.kind != step_kind::RETURN || tail.step.value < 0 || state.nodes [ static_cast < size_t > ( tail.step.value ) ].kind != node_kind::LOCAL )
		return false;

	int64_t local = state.nodes [ static_cast < size_t > ( tail.step.value ) ].value;
	int32_t stores = 0;

	for ( int32_t arm : arms ) {

		if ( !arm_returns ( state, arm, local, false ) )
			return false;

		stores += is_store_to ( state, last_real ( state, arm ), node_kind::LOCAL, local ) ? 1 : 0;

	}

	if ( !stores || method_count ( state, node_kind::LOCAL, local ) != 1 + stores )
		return false;

	for ( int32_t arm : arms )
		arm_returns ( state, arm, local, true );

	bool all = true;

	for ( int32_t arm : arms )
		all = all && ends_flow ( state, arm );

	if ( all )
		state.lists [ static_cast < size_t > ( list ) ].items.remove_at ( static_cast < size_t > ( next_at ) );

	return true;

}

void decompiler::managed::apply_idioms ( method_state& state, int32_t list, int32_t depth ) {

	if ( list < 0 || depth > 100 )
		return;

	base::list < int32_t > inner;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		child_lists ( state, state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ], inner );

		base::list < int32_t > copy = inner;

		for ( int32_t child : copy )
			apply_idioms ( state, child, depth + 1 );

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		if ( hidden_label ( state, state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ] ) )
			continue;

		bool changed = match_foreach_enumerator ( state, list, i ) || match_foreach_array ( state, list, i ) || match_lock ( state, list, i ) || match_using ( state, list, i );

		if ( changed ) {

			int32_t made = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];

			apply_idioms ( state, state.statements [ static_cast < size_t > ( made ) ].body, depth + 1 );

		}

		sink_returns ( state, list, i );

	}

}

bool decompiler::managed::initializer_value ( const method_state& state, int32_t node, int32_t depth ) {

	if ( node < 0 )
		return true;

	if ( depth > 100 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	switch ( item.kind ) {

		case node_kind::ARG:
		case node_kind::SELF:
		case node_kind::BASE:
		case node_kind::LOCAL:
		case node_kind::TEMP:
		case node_kind::SLOT:
		case node_kind::CAPTURED:
		case node_kind::CATCH_VALUE:
			return false;

		default:
			break;

	}

	if ( !initializer_value ( state, item.a, depth + 1 ) || !initializer_value ( state, item.b, depth + 1 ) || !initializer_value ( state, item.c, depth + 1 ) )
		return false;

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( !initializer_value ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], depth + 1 ) )
			return false;

	}

	return true;

}

bool decompiler::managed::consistent_prefix ( const method_state& state, uint32_t prefix ) {

	const loader::clr::model& source = *state.source;

	if ( !state.bytes || prefix > state.code_size )
		return false;

	for ( int32_t m = 0; m < source.methods.count ( ); m++ ) {

		const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( m ) ];
		uint64_t offset = 0;

		if ( m == state.method || info.owner != state.owner || !info.body || ( info.flags & 0x10 ) || !same_text_utf8 ( source.string ( info.name ), ".ctor" ) )
			continue;

		if ( !state.file->offset_of ( info.code, offset ) || offset + info.code_size > state.file->size )
			return false;

		const uint8_t* bytes = state.file->data + offset;
		bool same = info.code_size >= prefix;

		for ( uint32_t i = 0; same && i < prefix; i++ )
			same = bytes [ i ] == state.bytes [ i ];

		if ( same )
			continue;

		bool chained = false;

		for ( uint32_t at = 0; at < info.code_size && !chained; ) {

			cil::instruction ins;

			if ( !cil::decode ( bytes + at, info.code_size - at, info.code + at, ins ) )
				return false;

			if ( ins.code == 0x28 ) {

				int32_t target = source.method_token ( ins.token );

				if ( target >= 0 && source.methods [ static_cast < size_t > ( target ) ].owner == state.owner && same_text_utf8 ( source.string ( source.methods [ static_cast < size_t > ( target ) ].name ), ".ctor" ) )
					chained = true;
				else
					return false;

			}

			at += ins.length;

		}

		if ( !chained )
			return false;

	}

	return true;

}

void decompiler::managed::hoist_chain ( method_state& state ) {

	if ( !state.is_ctor || !state.has_this || state.body < 0 )
		return;

	base::list < int32_t > items;

	real_items ( state, state.body, items );

	int32_t call_at = -1;

	for ( int32_t i = 0; i < items.count ( ) && call_at < 0; i++ ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( items [ i ] ) ];

		if ( item.kind == statement_kind::STEP && item.step.kind == step_kind::EXPRESSION && item.step.value >= 0 ) {

			const il_node& call = state.nodes [ static_cast < size_t > ( item.step.value ) ];

			if ( call.kind == node_kind::CALL && ( call.shape == call_shape::BASE_CTOR || call.shape == call_shape::THIS_CTOR ) ) {

				call_at = i;

				continue;

			}

		}

		if ( item.kind != statement_kind::STEP || item.step.kind != step_kind::STORE )
			return;

		const il_node& target = state.nodes [ static_cast < size_t > ( item.step.target ) ];

		if ( target.kind != node_kind::FIELD || target.a < 0 || state.nodes [ static_cast < size_t > ( target.a ) ].kind != node_kind::SELF || !initializer_value ( state, item.step.value, 0 ) )
			return;

	}

	if ( call_at < 0 )
		return;

	int32_t call_statement = items [ call_at ];
	int32_t call = state.statements [ static_cast < size_t > ( call_statement ) ].step.value;

	if ( call_at > 0 ) {

		if ( state.nodes [ static_cast < size_t > ( call ) ].shape != call_shape::BASE_CTOR )
			return;

		uint64_t last = state.statements [ static_cast < size_t > ( items [ call_at - 1 ] ) ].address;

		if ( last < state.code || !consistent_prefix ( state, static_cast < uint32_t > ( last - state.code ) + 5 ) )
			return;

	}

	for ( int32_t i = 0; i < call_at; i++ ) {

		state.field_inits.push ( items [ i ] );
		remove_item ( state, state.body, items [ i ] );

	}

	state.chained = call;
	remove_item ( state, state.body, call_statement );

}

void decompiler::managed::mark_outs_node ( method_state& state, int32_t node, base::list < uint8_t >& assigned, int32_t depth ) {

	if ( node < 0 || depth > 200 )
		return;

	il_node item = state.nodes [ static_cast < size_t > ( node ) ];

	mark_outs_node ( state, item.a, assigned, depth + 1 );
	mark_outs_node ( state, item.b, assigned, depth + 1 );

	if ( item.kind != node_kind::NEW_OBJECT && item.kind != node_kind::NEW_ARRAY )
		mark_outs_node ( state, item.c, assigned, depth + 1 );

	for ( int32_t i = 0; i < item.count; i++ )
		mark_outs_node ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], assigned, depth + 1 );

	if ( item.kind != node_kind::CALL && item.kind != node_kind::NEW_OBJECT )
		return;

	const loader::clr::model* owner = nullptr;
	int32_t resolved = -1;
	bool tried = false;

	for ( int32_t i = 0; i < item.count; i++ ) {

		int32_t argument = state.arguments [ static_cast < size_t > ( item.first + i ) ];
		const il_node& value = state.nodes [ static_cast < size_t > ( argument ) ];

		if ( value.kind != node_kind::ADDRESS || value.a < 0 )
			continue;

		const il_node& inner = state.nodes [ static_cast < size_t > ( value.a ) ];
		bool out = false;

		if ( item.member.method >= 0 ) {

			uint32_t flags = param_flags ( *state.source, item.member.method, i + 1 );

			out = ( flags & 2 ) && !( flags & 1 );

		} else {

			if ( !tried ) {

				resolved = loader::clr::resolve_method ( *state.source, item.member.token ? item.member.token : item.token, owner );
				tried = true;

			}

			if ( resolved >= 0 && owner ) {

				uint32_t flags = loader::clr::parameter_flags ( *owner, resolved, i + 1 );

				out = ( flags & 2 ) && !( flags & 1 );

			} else if ( inner.kind == node_kind::LOCAL && inner.value >= 0 && inner.value < assigned.count ( ) )
				out = !assigned [ static_cast < size_t > ( inner.value ) ];

		}

		if ( out )
			state.nodes [ static_cast < size_t > ( argument ) ].flags |= node_out;

		if ( inner.kind == node_kind::LOCAL && inner.value >= 0 && inner.value < assigned.count ( ) )
			assigned [ static_cast < size_t > ( inner.value ) ] = 1;

	}

}

void decompiler::managed::mark_outs_list ( method_state& state, int32_t list, base::list < uint8_t >& assigned ) {

	if ( list < 0 )
		return;

	base::list < int32_t > roots;
	base::list < int32_t > inner;

	for ( int32_t k = 0; k < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); k++ ) {

		int32_t statement = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( k ) ];
		const cs_statement item = state.statements [ static_cast < size_t > ( statement ) ];

		statement_roots ( state, statement, roots );

		base::list < int32_t > copy = roots;

		for ( int32_t root : copy ) {

			if ( item.kind == statement_kind::STEP && item.step.kind == step_kind::STORE && root == item.step.target && root >= 0 && state.nodes [ static_cast < size_t > ( root ) ].kind == node_kind::LOCAL )
				continue;

			mark_outs_node ( state, root, assigned, 0 );

		}

		auto assign = [ & ] ( int32_t node ) {

			if ( node >= 0 && state.nodes [ static_cast < size_t > ( node ) ].kind == node_kind::LOCAL ) {

				int64_t local = state.nodes [ static_cast < size_t > ( node ) ].value;

				if ( local >= 0 && local < assigned.count ( ) )
					assigned [ static_cast < size_t > ( local ) ] = 1;

			}

		};

		if ( item.kind == statement_kind::STEP && item.step.kind == step_kind::STORE )
			assign ( item.step.target );

		if ( item.kind == statement_kind::FOREACH || item.kind == statement_kind::USING )
			assign ( item.step.target );

		if ( item.kind == statement_kind::FOR && item.init >= 0 ) {

			const cs_statement& init = state.statements [ static_cast < size_t > ( item.init ) ];

			mark_outs_node ( state, init.step.value, assigned, 0 );
			assign ( init.step.target );

		}

		for ( int32_t c = 0; c < item.catch_count; c++ ) {

			int32_t variable = state.catches [ static_cast < size_t > ( item.first_catch + c ) ].variable;

			if ( variable >= 0 && variable < assigned.count ( ) )
				assigned [ static_cast < size_t > ( variable ) ] = 1;

		}

		child_lists ( state, statement, inner );

		base::list < int32_t > lists = inner;

		for ( int32_t child : lists )
			mark_outs_list ( state, child, assigned );

		if ( item.kind == statement_kind::FOR && item.next >= 0 ) {

			const cs_statement& next = state.statements [ static_cast < size_t > ( item.next ) ];

			mark_outs_node ( state, next.step.value, assigned, 0 );
			assign ( next.step.target );

		}

	}

}

void decompiler::managed::mark_outs ( method_state& state ) {

	base::list < uint8_t > assigned;

	assigned.fill ( static_cast < size_t > ( state.locals.count ( ) ), 0 );
	mark_outs_list ( state, state.body, assigned );

}

void decompiler::managed::apply_all_idioms ( method_state& state ) {

	apply_idioms ( state, state.body, 0 );
	hoist_chain ( state );
	mark_outs ( state );

}
