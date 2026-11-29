#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/expressions/expressions.h"

bool decompiler::managed::hidden_label ( const method_state& state, int32_t statement ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	return item.kind == statement_kind::LABEL && !state.labeled [ static_cast < size_t > ( item.block ) ];

}

void decompiler::managed::real_items ( const method_state& state, int32_t list, base::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t item : state.lists [ static_cast < size_t > ( list ) ].items ) {

		if ( !hidden_label ( state, item ) )
			out.push ( item );

	}

}

bool decompiler::managed::only_statement ( const method_state& state, int32_t list, statement_kind kind, int32_t& found ) {

	base::list < int32_t > items;

	real_items ( state, list, items );
	found = items.count ( ) == 1 ? items [ 0 ] : -1;

	return found >= 0 && state.statements [ static_cast < size_t > ( found ) ].kind == kind;

}

bool decompiler::managed::has_continue ( const method_state& state, int32_t list ) {

	if ( list < 0 )
		return false;

	for ( int32_t index : state.lists [ static_cast < size_t > ( list ) ].items ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( index ) ];

		switch ( item.kind ) {

			case statement_kind::CONTINUE:
				return true;

			case statement_kind::IF:

				if ( has_continue ( state, item.body ) || has_continue ( state, item.other ) )
					return true;

				break;

			case statement_kind::SWITCH:

				for ( int32_t s = 0; s < item.section_count; s++ ) {

					if ( has_continue ( state, state.sections [ static_cast < size_t > ( item.first_section + s ) ].body ) )
						return true;

				}

				break;

			case statement_kind::USING:
			case statement_kind::LOCK:

				if ( has_continue ( state, item.body ) )
					return true;

				break;

			case statement_kind::TRY:

				if ( has_continue ( state, item.body ) )
					return true;

				for ( int32_t c = 0; c < item.catch_count; c++ ) {

					if ( has_continue ( state, state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body ) )
						return true;

				}

				break;

			default:
				break;

		}

	}

	return false;

}

void decompiler::managed::strip_continue ( method_state& state, int32_t list ) {

	if ( list < 0 )
		return;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		int32_t index = items [ static_cast < size_t > ( i ) ];

		if ( hidden_label ( state, index ) )
			continue;

		if ( state.statements [ static_cast < size_t > ( index ) ].kind == statement_kind::CONTINUE )
			items.remove_at ( static_cast < size_t > ( i ) );

		return;

	}

}

bool decompiler::managed::local_store ( const method_state& state, int32_t statement, int64_t& local ) {

	const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];

	if ( item.kind != statement_kind::STEP || item.step.kind != step_kind::STORE || item.step.target < 0 )
		return false;

	const il_node& target = state.nodes [ static_cast < size_t > ( item.step.target ) ];

	if ( target.kind == node_kind::CAPTURED ) {

		local = -2 - target.value;

		return true;

	}

	if ( target.kind != node_kind::LOCAL )
		return false;

	local = target.value;

	return true;

}

bool decompiler::managed::uses_local ( const method_state& state, int32_t tree, int64_t local ) {

	if ( tree < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( tree ) ];

	if ( item.kind == node_kind::LOCAL && item.value == local )
		return true;

	if ( item.kind == node_kind::CAPTURED && -2 - item.value == local )
		return true;

	if ( uses_local ( state, item.a, local ) || uses_local ( state, item.b, local ) || uses_local ( state, item.c, local ) )
		return true;

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( uses_local ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], local ) )
			return true;

	}

	return false;

}

bool decompiler::managed::simple_value ( const method_state& state, int32_t node ) {

	if ( node < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	return is_constant ( item ) || item.kind == node_kind::LOCAL || item.kind == node_kind::ARG || item.kind == node_kind::SELF;

}

void decompiler::managed::refine_loop ( method_state& state, int32_t list, int32_t index ) {

	int32_t statement = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( index ) ];
	cs_statement& loop = state.statements [ static_cast < size_t > ( statement ) ];
	int32_t body = loop.body;
	base::list < int32_t > items;

	if ( loop.kind != statement_kind::WHILE || loop.condition >= 0 )
		return;

	strip_continue ( state, body );
	real_items ( state, body, items );

	if ( items.count ( ) == 2 ) {

		const cs_statement& first = state.statements [ static_cast < size_t > ( items [ 0 ] ) ];
		const cs_statement& second = state.statements [ static_cast < size_t > ( items [ 1 ] ) ];

		base::list < int32_t > inner_items;

		if ( first.kind == statement_kind::IF )
			real_items ( state, first.body, inner_items );

		if ( first.kind == statement_kind::IF && first.other < 0 && second.kind == statement_kind::BREAK && !inner_items.empty ( ) && state.statements [ static_cast < size_t > ( inner_items.back ( ) ) ].kind == statement_kind::CONTINUE ) {

			int32_t inner = first.body;
			int32_t condition = first.condition;

			strip_continue ( state, inner );
			state.statements [ static_cast < size_t > ( statement ) ].condition = condition;
			state.statements [ static_cast < size_t > ( statement ) ].body = inner;

			return;

		}

	}

	if ( !items.empty ( ) ) {

		const cs_statement& first = state.statements [ static_cast < size_t > ( items [ 0 ] ) ];
		int32_t only = -1;

		if ( first.kind == statement_kind::IF && first.other < 0 && only_statement ( state, first.body, statement_kind::BREAK, only ) ) {

			int32_t condition = negate ( state, first.condition );
			base::list < int32_t >& raw = state.lists [ static_cast < size_t > ( body ) ].items;

			for ( int32_t k = 0; k < raw.count ( ); k++ ) {

				if ( raw [ static_cast < size_t > ( k ) ] == items [ 0 ] ) {

					raw.remove_at ( static_cast < size_t > ( k ) );

					break;

				}

			}

			state.statements [ static_cast < size_t > ( statement ) ].condition = condition;

			return;

		}

	}

	if ( has_continue ( state, body ) || items.empty ( ) )
		return;

	const cs_statement& last = state.statements [ static_cast < size_t > ( items.back ( ) ) ];
	int32_t only = -1;

	if ( last.kind == statement_kind::IF && last.other < 0 && only_statement ( state, last.body, statement_kind::BREAK, only ) ) {

		int32_t condition = negate ( state, last.condition );
		base::list < int32_t >& raw = state.lists [ static_cast < size_t > ( body ) ].items;

		for ( int32_t k = raw.count ( ) - 1; k >= 0; k-- ) {

			if ( raw [ static_cast < size_t > ( k ) ] == items.back ( ) ) {

				raw.remove_at ( static_cast < size_t > ( k ) );

				break;

			}

		}

		state.statements [ static_cast < size_t > ( statement ) ].kind = statement_kind::DO_WHILE;
		state.statements [ static_cast < size_t > ( statement ) ].condition = condition;

	}

}

bool decompiler::managed::refine_for ( method_state& state, int32_t list, int32_t index ) {

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	if ( index < 1 )
		return false;

	int32_t statement = items [ static_cast < size_t > ( index ) ];
	int32_t before = items [ static_cast < size_t > ( index - 1 ) ];
	const cs_statement& loop = state.statements [ static_cast < size_t > ( statement ) ];
	int64_t local = -1;
	int64_t stepped = -1;

	if ( loop.kind != statement_kind::WHILE || loop.condition < 0 || !local_store ( state, before, local ) || !uses_local ( state, loop.condition, local ) || has_continue ( state, loop.body ) )
		return false;

	base::list < int32_t > body;

	real_items ( state, loop.body, body );

	if ( body.count ( ) < 2 || !local_store ( state, body.back ( ), stepped ) || stepped != local )
		return false;

	const il_step& step = state.statements [ static_cast < size_t > ( body.back ( ) ) ].step;

	if ( !uses_local ( state, step.value, local ) )
		return false;

	base::list < int32_t >& inner = state.lists [ static_cast < size_t > ( loop.body ) ].items;

	for ( int32_t k = inner.count ( ) - 1; k >= 0; k-- ) {

		if ( inner [ static_cast < size_t > ( k ) ] == body.back ( ) ) {

			inner.remove_at ( static_cast < size_t > ( k ) );

			break;

		}

	}

	cs_statement& fixed = state.statements [ static_cast < size_t > ( statement ) ];

	fixed.kind = statement_kind::FOR;
	fixed.init = before;
	fixed.next = body.back ( );
	items.remove_at ( static_cast < size_t > ( index - 1 ) );

	return true;

}

bool decompiler::managed::refine_return ( method_state& state, int32_t list, int32_t index ) {

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;
	int32_t statement = items [ static_cast < size_t > ( index ) ];
	const cs_statement& test = state.statements [ static_cast < size_t > ( statement ) ];
	int32_t only = -1;

	if ( test.kind != statement_kind::IF || test.other >= 0 || !only_statement ( state, test.body, statement_kind::STEP, only ) )
		return false;

	int32_t next = -1;

	for ( int32_t k = index + 1; k < items.count ( ); k++ ) {

		if ( hidden_label ( state, items [ static_cast < size_t > ( k ) ] ) )
			continue;

		next = k;

		break;

	}

	if ( next < 0 )
		return false;

	const cs_statement& yes = state.statements [ static_cast < size_t > ( only ) ];
	const cs_statement& no = state.statements [ static_cast < size_t > ( items [ static_cast < size_t > ( next ) ] ) ];

	if ( yes.step.kind != step_kind::RETURN || no.kind != statement_kind::STEP || no.step.kind != step_kind::RETURN || yes.step.value < 0 || no.step.value < 0 )
		return false;

	int32_t a = yes.step.value;
	int32_t b = no.step.value;
	bool logical = state.nodes [ static_cast < size_t > ( a ) ].kind == node_kind::BOOL || state.nodes [ static_cast < size_t > ( b ) ].kind == node_kind::BOOL;

	bool constants = is_constant ( state.nodes [ static_cast < size_t > ( a ) ] ) && is_constant ( state.nodes [ static_cast < size_t > ( b ) ] );

	if ( !logical && ( constants || !( simple_value ( state, a ) && simple_value ( state, b ) ) ) )
		return false;

	int32_t condition = test.condition;

	if ( state.nodes [ static_cast < size_t > ( condition ) ].kind == node_kind::LOGIC_NOT && !logical ) {

		int32_t hold = a;

		condition = state.nodes [ static_cast < size_t > ( condition ) ].a;
		a = b;
		b = hold;

	}

	int32_t merged = make_ternary ( state, condition, a, b );
	int32_t target = items [ static_cast < size_t > ( next ) ];

	state.statements [ static_cast < size_t > ( target ) ].step.value = merged;
	state.statements [ static_cast < size_t > ( target ) ].address = state.statements [ static_cast < size_t > ( statement ) ].address;
	items.remove_at ( static_cast < size_t > ( index ) );

	return true;

}

void decompiler::managed::refine_try ( method_state& state, int32_t statement ) {

	const cs_statement& outer = state.statements [ static_cast < size_t > ( statement ) ];
	int32_t only = -1;

	if ( outer.kind != statement_kind::TRY || outer.catch_count != 1 || state.catches [ static_cast < size_t > ( outer.first_catch ) ].kind != scope_kind::FINALLY || !only_statement ( state, outer.body, statement_kind::TRY, only ) )
		return;

	const cs_statement& inner = state.statements [ static_cast < size_t > ( only ) ];

	for ( int32_t c = 0; c < inner.catch_count; c++ ) {

		scope_kind kind = state.catches [ static_cast < size_t > ( inner.first_catch + c ) ].kind;

		if ( kind == scope_kind::FINALLY || kind == scope_kind::FAULT )
			return;

	}

	int32_t first = state.catches.count ( );
	int32_t inner_first = inner.first_catch;
	int32_t inner_count = inner.catch_count;
	int32_t inner_body = inner.body;
	cs_catch tail = state.catches [ static_cast < size_t > ( outer.first_catch ) ];

	for ( int32_t c = 0; c < inner_count; c++ ) {

		cs_catch copy = state.catches [ static_cast < size_t > ( inner_first + c ) ];

		state.catches.push ( copy );

	}

	state.catches.push ( tail );

	cs_statement& fixed = state.statements [ static_cast < size_t > ( statement ) ];

	fixed.body = inner_body;
	fixed.first_catch = first;
	fixed.catch_count = inner_count + 1;

}

void decompiler::managed::trim_goto ( method_state& state, int32_t list, int32_t block, int32_t depth ) {

	if ( list < 0 || depth > 64 )
		return;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( list ) ].items;

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		int32_t index = items [ static_cast < size_t > ( i ) ];

		if ( hidden_label ( state, index ) )
			continue;

		const cs_statement& item = state.statements [ static_cast < size_t > ( index ) ];

		if ( item.kind == statement_kind::GOTO && item.block == block )
			items.remove_at ( static_cast < size_t > ( i ) );
		else if ( item.kind == statement_kind::IF ) {

			int32_t body = item.body;
			int32_t other = item.other;

			trim_goto ( state, body, block, depth + 1 );
			trim_goto ( state, other, block, depth + 1 );

		} else if ( item.kind == statement_kind::TRY ) {

			int32_t body = item.body;
			int32_t first = item.first_catch;
			int32_t count = item.catch_count;

			trim_goto ( state, body, block, depth + 1 );

			for ( int32_t c = 0; c < count; c++ ) {

				if ( state.catches [ static_cast < size_t > ( first + c ) ].kind != scope_kind::FINALLY && state.catches [ static_cast < size_t > ( first + c ) ].kind != scope_kind::FAULT )
					trim_goto ( state, state.catches [ static_cast < size_t > ( first + c ) ].body, block, depth + 1 );

			}

		}

		return;

	}

}

void decompiler::managed::drop_leave_gotos ( method_state& state, int32_t list, int32_t depth ) {

	if ( list < 0 || depth > 100 )
		return;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t index = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];
		const cs_statement item = state.statements [ static_cast < size_t > ( index ) ];

		drop_leave_gotos ( state, item.body, depth + 1 );
		drop_leave_gotos ( state, item.other, depth + 1 );

		for ( int32_t s = 0; s < item.section_count; s++ )
			drop_leave_gotos ( state, state.sections [ static_cast < size_t > ( item.first_section + s ) ].body, depth + 1 );

		for ( int32_t c = 0; c < item.catch_count; c++ )
			drop_leave_gotos ( state, state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body, depth + 1 );

		if ( item.kind != statement_kind::TRY )
			continue;

		int32_t follow = -1;

		for ( int32_t k = i + 1; k < state.lists [ static_cast < size_t > ( list ) ].items.count ( ) && follow < 0; k++ ) {

			const cs_statement& next = state.statements [ static_cast < size_t > ( state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( k ) ] ) ];

			if ( next.kind != statement_kind::LABEL )
				break;

			follow = next.block;

		}

		if ( follow < 0 )
			continue;

		trim_goto ( state, item.body, follow, 0 );

		for ( int32_t c = 0; c < item.catch_count; c++ ) {

			const cs_catch& part = state.catches [ static_cast < size_t > ( item.first_catch + c ) ];

			if ( part.kind != scope_kind::FINALLY && part.kind != scope_kind::FAULT )
				trim_goto ( state, part.body, follow, 0 );

		}

	}

}

void decompiler::managed::mark_gotos ( method_state& state, int32_t list, int32_t depth ) {

	if ( list < 0 || depth > 100 )
		return;

	for ( int32_t index : state.lists [ static_cast < size_t > ( list ) ].items ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( index ) ];

		if ( item.kind == statement_kind::GOTO && item.block >= 0 )
			state.labeled [ static_cast < size_t > ( item.block ) ] = 1;

		mark_gotos ( state, item.body, depth + 1 );
		mark_gotos ( state, item.other, depth + 1 );

		for ( int32_t s = 0; s < item.section_count; s++ )
			mark_gotos ( state, state.sections [ static_cast < size_t > ( item.first_section + s ) ].body, depth + 1 );

		for ( int32_t c = 0; c < item.catch_count; c++ )
			mark_gotos ( state, state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body, depth + 1 );

	}

}

void decompiler::managed::relabel ( method_state& state ) {

	for ( uint8_t& flag : state.labeled )
		flag = 0;

	mark_gotos ( state, state.body, 0 );

}

void decompiler::managed::strip_return ( method_state& state ) {

	if ( state.body < 0 )
		return;

	base::list < int32_t >& items = state.lists [ static_cast < size_t > ( state.body ) ].items;

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		int32_t index = items [ static_cast < size_t > ( i ) ];

		if ( hidden_label ( state, index ) )
			continue;

		const cs_statement& item = state.statements [ static_cast < size_t > ( index ) ];

		if ( item.kind == statement_kind::STEP && item.step.kind == step_kind::RETURN && item.step.value < 0 )
			items.remove_at ( static_cast < size_t > ( i ) );

		return;

	}

}

void decompiler::managed::refine ( method_state& state, int32_t list ) {

	if ( list < 0 )
		return;

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t index = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];
		cs_statement item = state.statements [ static_cast < size_t > ( index ) ];

		refine ( state, item.body );
		refine ( state, item.other );

		for ( int32_t s = 0; s < item.section_count; s++ )
			refine ( state, state.sections [ static_cast < size_t > ( item.first_section + s ) ].body );

		for ( int32_t c = 0; c < item.catch_count; c++ )
			refine ( state, state.catches [ static_cast < size_t > ( item.first_catch + c ) ].body );

	}

	for ( int32_t i = 0; i < state.lists [ static_cast < size_t > ( list ) ].items.count ( ); i++ ) {

		int32_t index = state.lists [ static_cast < size_t > ( list ) ].items [ static_cast < size_t > ( i ) ];
		cs_statement& item = state.statements [ static_cast < size_t > ( index ) ];

		if ( item.kind == statement_kind::TRY ) {

			refine_try ( state, index );

			continue;

		}

		if ( item.kind == statement_kind::IF && item.other >= 0 ) {

			base::list < int32_t > then_items;

			real_items ( state, item.body, then_items );

			if ( then_items.empty ( ) ) {

				int32_t other = item.other;
				int32_t condition = negate ( state, state.statements [ static_cast < size_t > ( index ) ].condition );

				state.statements [ static_cast < size_t > ( index ) ].condition = condition;
				state.statements [ static_cast < size_t > ( index ) ].body = other;
				state.statements [ static_cast < size_t > ( index ) ].other = -1;

			}

			continue;

		}

		if ( item.kind == statement_kind::WHILE ) {

			refine_loop ( state, list, i );

			if ( refine_for ( state, list, i ) )
				i--;

			continue;

		}

		if ( item.kind == statement_kind::IF && refine_return ( state, list, i ) )
			i--;

	}

}
