#include "decompiler/managed/strings/strings.h"
#include "decompiler/managed/walk/walk.h"
#include "decompiler/managed/types/types.h"

bool decompiler::managed::subject_node ( const method_state& state, int32_t node, const string_subject& subject ) {

	return node >= 0 && state.nodes [ static_cast < size_t > ( node ) ].kind == subject.kind && state.nodes [ static_cast < size_t > ( node ) ].value == subject.index;

}

bool decompiler::managed::derived_local ( const method_state& state, int32_t node, const string_subject& subject ) {

	if ( node < 0 || state.nodes [ static_cast < size_t > ( node ) ].kind != node_kind::LOCAL )
		return false;

	for ( int64_t local : subject.derived ) {

		if ( local == state.nodes [ static_cast < size_t > ( node ) ].value )
			return true;

	}

	return false;

}

bool decompiler::managed::string_test ( const method_state& state, int32_t node, const string_subject& subject, int32_t depth ) {

	if ( node < 0 || depth > 32 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( node ) ];

	if ( subject_node ( state, node, subject ) || derived_local ( state, node, subject ) )
		return true;

	switch ( item.kind ) {

		case node_kind::INT:
		case node_kind::LONG:
		case node_kind::CHAR:
		case node_kind::STRING:
		case node_kind::NULL_REF:
		case node_kind::BOOL:
			return true;

		case node_kind::COMPARE:
		case node_kind::BINARY:
			return string_test ( state, item.a, subject, depth + 1 ) && string_test ( state, item.b, subject, depth + 1 );

		case node_kind::LOGIC_NOT:
		case node_kind::CONVERT:
			return string_test ( state, item.a, subject, depth + 1 );

		case node_kind::CALL: {

			bool known = same_text_utf8 ( item.member.name, "op_Equality" ) || same_text_utf8 ( item.member.name, "Equals" ) || same_text_utf8 ( item.member.name, "get_Length" ) || same_text_utf8 ( item.member.name, "get_Chars" ) || same_text_utf8 ( item.member.name, "ComputeStringHash" );

			if ( !known )
				return false;

			if ( item.a >= 0 && !subject_node ( state, item.a, subject ) )
				return false;

			for ( int32_t i = 0; i < item.count; i++ ) {

				if ( !string_test ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], subject, depth + 1 ) )
					return false;

			}

			return true;

		}

		default:
			return false;

	}

}

bool decompiler::managed::literal_test ( const method_state& state, int32_t condition, int32_t& variable, uint32_t& token, bool& positive ) {

	positive = true;

	while ( condition >= 0 && state.nodes [ static_cast < size_t > ( condition ) ].kind == node_kind::LOGIC_NOT ) {

		positive = !positive;
		condition = state.nodes [ static_cast < size_t > ( condition ) ].a;

	}

	if ( condition < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( condition ) ];

	if ( item.kind != node_kind::CALL || ( !same_text_utf8 ( item.member.name, "op_Equality" ) && !same_text_utf8 ( item.member.name, "Equals" ) ) )
		return false;

	int32_t left = -1;
	int32_t right = -1;

	if ( item.a < 0 && item.count == 2 ) {

		left = state.arguments [ static_cast < size_t > ( item.first ) ];
		right = state.arguments [ static_cast < size_t > ( item.first + 1 ) ];

	} else if ( item.a >= 0 && item.count == 1 ) {

		left = item.a;
		right = state.arguments [ static_cast < size_t > ( item.first ) ];

	} else
		return false;

	if ( state.nodes [ static_cast < size_t > ( left ) ].kind == node_kind::STRING ) {

		int32_t hold = left;

		left = right;
		right = hold;

	}

	const il_node& literal = state.nodes [ static_cast < size_t > ( right ) ];
	const il_node& value = state.nodes [ static_cast < size_t > ( left ) ];

	if ( literal.kind != node_kind::STRING || ( value.kind != node_kind::LOCAL && value.kind != node_kind::ARG ) )
		return false;

	variable = left;
	token = literal.token;

	return true;

}

bool decompiler::managed::null_test_of ( const method_state& state, int32_t condition, int32_t& variable ) {

	while ( condition >= 0 && state.nodes [ static_cast < size_t > ( condition ) ].kind == node_kind::LOGIC_NOT )
		condition = state.nodes [ static_cast < size_t > ( condition ) ].a;

	if ( condition < 0 )
		return false;

	const il_node& item = state.nodes [ static_cast < size_t > ( condition ) ];

	if ( item.kind != node_kind::COMPARE || ( item.op != op_kind::EQ && item.op != op_kind::NE ) || item.b < 0 || state.nodes [ static_cast < size_t > ( item.b ) ].kind != node_kind::NULL_REF )
		return false;

	const il_node& value = state.nodes [ static_cast < size_t > ( item.a ) ];

	if ( ( value.kind != node_kind::LOCAL && value.kind != node_kind::ARG ) || value.type.kind != value_kind::STRING )
		return false;

	variable = item.a;

	return true;

}

bool decompiler::managed::derived_store ( const method_state& state, const il_step& step, string_subject& subject ) {

	if ( step.kind != step_kind::STORE || step.target < 0 || step.value < 0 || state.nodes [ static_cast < size_t > ( step.target ) ].kind != node_kind::LOCAL )
		return false;

	const il_node& value = state.nodes [ static_cast < size_t > ( step.value ) ];

	if ( value.kind != node_kind::CALL || !string_test ( state, step.value, subject, 0 ) )
		return false;

	bool usable = false;

	for ( int32_t i = 0; i < value.count; i++ )
		usable = usable || subject_node ( state, state.arguments [ static_cast < size_t > ( value.first + i ) ], subject );

	usable = usable || subject_node ( state, value.a, subject );

	if ( !usable )
		return false;

	subject.derived.push ( state.nodes [ static_cast < size_t > ( step.target ) ].value );

	return true;

}

bool decompiler::managed::decision_block ( const method_state& state, int32_t block, string_subject& subject, bool head ) {

	const il_block& item = state.blocks [ static_cast < size_t > ( block ) ];

	if ( item.absorbed || !item.simulated || item.entry_depth > 0 || item.entry_value >= 0 )
		return false;

	int32_t first = 0;

	if ( head ) {

		first = item.steps.count ( );

		while ( first > 0 ) {

			string_subject probe = subject;

			if ( !derived_store ( state, item.steps [ static_cast < size_t > ( first - 1 ) ], probe ) )
				break;

			first--;

		}

	}

	for ( int32_t i = first; i < item.steps.count ( ); i++ ) {

		if ( !derived_store ( state, item.steps [ static_cast < size_t > ( i ) ], subject ) )
			return false;

	}

	if ( item.exit == exit_kind::BRANCH )
		return string_test ( state, item.condition, subject, 0 );

	if ( item.exit == exit_kind::SWITCH )
		return string_test ( state, item.value, subject, 0 );

	return false;

}

bool decompiler::managed::match_string_switch ( method_state& state, int32_t head ) {

	const il_block& start = state.blocks [ static_cast < size_t > ( head ) ];

	if ( start.absorbed || !start.simulated || start.exit != exit_kind::BRANCH )
		return false;

	int32_t variable = -1;
	uint32_t token = 0;
	bool positive = true;

	if ( !literal_test ( state, start.condition, variable, token, positive ) && !null_test_of ( state, start.condition, variable ) ) {

		for ( const il_step& step : start.steps ) {

			if ( step.kind != step_kind::STORE || step.value < 0 || state.nodes [ static_cast < size_t > ( step.value ) ].kind != node_kind::CALL )
				continue;

			const il_node& call = state.nodes [ static_cast < size_t > ( step.value ) ];

			if ( same_text_utf8 ( call.member.name, "ComputeStringHash" ) && call.count == 1 )
				variable = state.arguments [ static_cast < size_t > ( call.first ) ];

		}

	}

	if ( variable < 0 || state.nodes [ static_cast < size_t > ( variable ) ].type.kind != value_kind::STRING )
		return false;

	string_subject subject;

	subject.kind = state.nodes [ static_cast < size_t > ( variable ) ].kind;
	subject.index = state.nodes [ static_cast < size_t > ( variable ) ].value;
	subject.node = variable;

	if ( subject.kind != node_kind::LOCAL && subject.kind != node_kind::ARG )
		return false;

	int32_t count = state.blocks.count ( );
	base::list < uint8_t > inside;
	base::list < int32_t > preds;
	base::list < int32_t > members;

	inside.fill ( static_cast < size_t > ( count ), 0 );
	preds.fill ( static_cast < size_t > ( count ), 0 );

	auto through = [ & ] ( int32_t target ) {

		for ( int32_t guard = 0; target >= 0 && guard < 16; guard++ ) {

			const il_block& item = state.blocks [ static_cast < size_t > ( target ) ];
			bool entry = false;

			for ( const il_scope& scope : state.scopes )
				entry = entry || scope.entry == target;

			if ( entry || item.absorbed || !item.steps.empty ( ) || item.entry_depth > 0 || item.entry_value >= 0 || ( item.exit != exit_kind::JUMP && item.exit != exit_kind::FALL ) || item.taken < 0 || item.taken == target || state.blocks [ static_cast < size_t > ( item.taken ) ].scope != item.scope )
				break;

			target = item.taken;

		}

		return target;

	};

	auto targets = [ & ] ( const il_block& item, base::list < int32_t >& out ) {

		out.clear ( );

		if ( item.exit == exit_kind::BRANCH ) {

			out.push ( through ( item.taken ) );
			out.push ( through ( item.fall ) );

		} else if ( item.exit == exit_kind::SWITCH ) {

			for ( int32_t target : item.cases )
				out.push ( through ( target ) );

			out.push ( through ( item.fall ) );

		} else if ( item.exit == exit_kind::JUMP || item.exit == exit_kind::FALL || item.exit == exit_kind::LEAVE )
			out.push ( through ( item.taken ) );

	};

	base::list < int32_t > next;

	for ( int32_t b = 0; b < count; b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( item.absorbed || !item.simulated || through ( b ) != b )
			continue;

		targets ( item, next );

		for ( int32_t target : next ) {

			if ( target >= 0 )
				preds [ static_cast < size_t > ( target ) ]++;

		}

	}

	for ( const il_scope& scope : state.scopes ) {

		if ( scope.entry >= 0 )
			preds [ static_cast < size_t > ( scope.entry ) ] += 2;

	}

	if ( !decision_block ( state, head, subject, true ) )
		return false;

	inside [ static_cast < size_t > ( head ) ] = 1;
	members.push ( head );

	for ( bool grew = true; grew; ) {

		grew = false;

		for ( int32_t k = 0; k < members.count ( ); k++ ) {

			targets ( state.blocks [ static_cast < size_t > ( members [ k ] ) ], next );

			for ( int32_t target : next ) {

				if ( target < 0 || inside [ static_cast < size_t > ( target ) ] || state.blocks [ static_cast < size_t > ( target ) ].scope != start.scope )
					continue;

				int32_t from = 0;

				for ( int32_t m : members ) {

					base::list < int32_t > out;

					targets ( state.blocks [ static_cast < size_t > ( m ) ], out );

					for ( int32_t value : out )
						from += value == target ? 1 : 0;

				}

				string_subject probe = subject;

				if ( from != preds [ static_cast < size_t > ( target ) ] || !decision_block ( state, target, probe, false ) )
					continue;

				subject = probe;
				inside [ static_cast < size_t > ( target ) ] = 1;
				members.push ( target );
				grew = true;

			}

		}

	}

	base::list < int32_t > labels;
	base::list < uint32_t > strings;
	int32_t fallback = -1;
	bool broken = false;

	for ( int32_t m : members ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( m ) ];
		int32_t literal_target = -1;
		int32_t tested = -1;
		uint32_t literal = 0;
		bool sense = true;

		if ( item.exit == exit_kind::BRANCH && literal_test ( state, item.condition, tested, literal, sense ) && subject_node ( state, tested, subject ) )
			literal_target = through ( sense ? item.taken : item.fall );

		targets ( item, next );

		for ( int32_t target : next ) {

			if ( target < 0 || inside [ static_cast < size_t > ( target ) ] )
				continue;

			if ( target == literal_target && literal_target >= 0 ) {

				bool seen = false;

				for ( int32_t k = 0; k < strings.count ( ); k++ ) {

					if ( strings [ k ] == literal ) {

						seen = true;
						broken = broken || labels [ k ] != target;

					}

				}

				if ( !seen ) {

					labels.push ( target );
					strings.push ( literal );

				}

				continue;

			}

			if ( fallback >= 0 && fallback != target )
				broken = true;

			fallback = target;

		}

	}

	if ( broken || strings.count ( ) < 2 )
		return false;

	for ( int32_t b = 0; b < count; b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];

		if ( inside [ static_cast < size_t > ( b ) ] || item.absorbed || !item.simulated )
			continue;

		for ( int64_t local : subject.derived ) {

			bool used = node_count ( state, item.condition, node_kind::LOCAL, local, 0 ) || node_count ( state, item.value, node_kind::LOCAL, local, 0 );

			for ( const il_step& step : item.steps )
				used = used || node_count ( state, step.value, node_kind::LOCAL, local, 0 ) || node_count ( state, step.target, node_kind::LOCAL, local, 0 );

			if ( used )
				return false;

		}

	}

	string_subject kept;

	kept.kind = subject.kind;
	kept.index = subject.index;

	il_block& fixed = state.blocks [ static_cast < size_t > ( head ) ];
	int32_t first = fixed.steps.count ( );

	while ( first > 0 && derived_store ( state, fixed.steps [ static_cast < size_t > ( first - 1 ) ], kept ) )
		first--;

	fixed.steps.resize ( static_cast < size_t > ( first ) );
	fixed.exit = exit_kind::SWITCH;
	fixed.string_switch = true;
	fixed.value = variable;
	fixed.condition = -1;
	fixed.taken = -1;
	fixed.fall = fallback;
	fixed.cases = labels;
	fixed.strings = strings;

	for ( int32_t m : members ) {

		if ( m != head )
			state.blocks [ static_cast < size_t > ( m ) ].absorbed = true;

	}

	return true;

}

void decompiler::managed::string_switches ( method_state& state ) {

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ )
		match_string_switch ( state, b );

}
