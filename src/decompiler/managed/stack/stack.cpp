#include "decompiler/managed/stack/stack.h"
#include "decompiler/managed/calls/calls.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/members/members.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/printer/printer.h"

int32_t decompiler::managed::pop_value ( method_state& state, stack_frame& frame ) {

	if ( frame.values.empty ( ) ) {

		state.failed = true;

		return add_constant ( state, 0, value_kind::INT32 );

	}

	int32_t value = frame.values.back ( );

	frame.values.pop ( );

	return value;

}

void decompiler::managed::push_value ( stack_frame& frame, int32_t value ) {

	frame.values.push ( value );

}

int32_t decompiler::managed::new_temp ( method_state& state, const sig_type& type ) {

	state.temps.push ( type );

	return state.temps.count ( ) - 1;

}

int32_t decompiler::managed::make_store_target ( method_state& state, node_kind kind, int64_t index ) {

	return make_load ( state, kind, index );

}

void decompiler::managed::materialize ( method_state& state, stack_frame& frame, int32_t value, uint64_t address ) {

	il_node copy = state.nodes [ static_cast < size_t > ( value ) ];
	int32_t temp = new_temp ( state, copy.type );
	int32_t moved = add_node ( state, copy.kind );

	state.nodes [ static_cast < size_t > ( moved ) ] = copy;
	state.nodes [ static_cast < size_t > ( moved ) ].flags &= static_cast < uint8_t > ( ~node_shared );

	il_node& slot = state.nodes [ static_cast < size_t > ( value ) ];

	slot = il_node ( );
	slot.kind = node_kind::TEMP;
	slot.value = temp;
	slot.type = copy.type;

	il_step& step = frame.steps.emplace ( );

	step.kind = step_kind::STORE;
	step.target = make_load ( state, node_kind::TEMP, temp );
	step.value = moved;
	step.address = address;

}

void decompiler::managed::emit_step ( method_state& state, stack_frame& frame, step_kind kind, int32_t target, int32_t value, uint64_t address ) {

	const il_node* stored = target >= 0 ? &state.nodes [ static_cast < size_t > ( target ) ] : nullptr;
	node_kind stored_kind = stored ? stored->kind : node_kind::INT;
	int64_t stored_index = stored ? stored->value : -1;

	for ( int32_t i = 0; i < frame.values.count ( ); i++ ) {

		int32_t entry = frame.values [ static_cast < size_t > ( i ) ];
		const il_node& item = state.nodes [ static_cast < size_t > ( entry ) ];
		bool touched = uses_node ( state, value, entry ) || uses_node ( state, target, entry );
		bool needed = false;

		if ( item.flags & node_shared )
			needed = touched;
		else if ( !pure_node ( state, entry ) )
			needed = true;
		else if ( ( item.kind == node_kind::LOCAL || item.kind == node_kind::ARG ) && item.kind == stored_kind && item.value == stored_index )
			needed = true;

		if ( needed )
			materialize ( state, frame, entry, address );

	}

	il_step& step = frame.steps.emplace ( );

	step.kind = kind;
	step.target = target;
	step.value = value;
	step.address = address;

}

void decompiler::managed::spill_stack ( method_state& state, stack_frame& frame, int32_t successor, uint64_t address ) {

	if ( successor < 0 || frame.values.empty ( ) )
		return;

	il_block& next = state.blocks [ static_cast < size_t > ( successor ) ];

	for ( int32_t i = 0; i < frame.values.count ( ); i++ ) {

		for ( int32_t k = i + 1; k < frame.values.count ( ); k++ ) {

			if ( frame.values [ static_cast < size_t > ( i ) ] == frame.values [ static_cast < size_t > ( k ) ] && !pure_node ( state, frame.values [ static_cast < size_t > ( i ) ] ) )
				materialize ( state, frame, frame.values [ static_cast < size_t > ( i ) ], address );

		}

	}

	if ( next.entry_depth < 0 ) {

		next.entry_depth = frame.values.count ( );
		next.first_slot = state.slots.count ( );

		for ( int32_t value : frame.values )
			state.slots.push ( state.nodes [ static_cast < size_t > ( value ) ].type );

	}

	for ( int32_t i = 0; i < frame.values.count ( ) && i < next.entry_depth; i++ ) {

		int32_t value = frame.values [ static_cast < size_t > ( i ) ];
		const il_node& item = state.nodes [ static_cast < size_t > ( value ) ];

		if ( item.kind == node_kind::SLOT && item.value == next.first_slot + i )
			continue;

		il_step& step = frame.steps.emplace ( );

		step.kind = step_kind::STORE;
		step.target = make_load ( state, node_kind::SLOT, next.first_slot + i );
		step.value = value;
		step.address = address;

	}

}

bool decompiler::managed::join_owned ( const method_state& state, const stack_frame& frame, int32_t join ) {

	for ( const il_scope& item : state.scopes ) {

		if ( item.entry == join )
			return false;

	}

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( b ) ];
		bool targets = item.taken == join || item.fall == join;

		for ( int32_t target : item.cases )
			targets = targets || target == join;

		if ( !targets || b == frame.home )
			continue;

		bool mine = false;

		for ( int32_t extra : frame.absorbed )
			mine = mine || extra == b;

		if ( !mine )
			return false;

	}

	return true;

}

void decompiler::managed::raw_predecessors ( method_state& state, base::list < int32_t >& counts ) {

	counts.fill ( static_cast < size_t > ( state.blocks.count ( ) ), 0 );

	auto add = [ & ] ( int32_t target ) {

		if ( target >= 0 )
			counts [ static_cast < size_t > ( target ) ]++;

	};

	for ( const il_block& item : state.blocks ) {

		switch ( item.exit ) {

			case exit_kind::FALL:
			case exit_kind::JUMP:
			case exit_kind::LEAVE:
				add ( item.taken );
				break;

			case exit_kind::BRANCH:
				add ( item.taken );
				add ( item.fall );
				break;

			case exit_kind::SWITCH:

				for ( int32_t target : item.cases )
					add ( target );

				add ( item.fall );

				break;

			default:
				break;

		}

	}

	for ( const il_scope& item : state.scopes ) {

		if ( item.entry >= 0 )
			counts [ static_cast < size_t > ( item.entry ) ] += 2;

	}

}

bool decompiler::managed::run_block ( method_state& state, int32_t block, stack_frame& frame, const base::list < int32_t >& counts, int32_t depth ) {

	int32_t current = block;

	frame.home = block;

	for ( int32_t guard = 0; current >= 0 && guard < 64; guard++ ) {

		const il_block& item = state.blocks [ static_cast < size_t > ( current ) ];

		for ( int32_t i = 0; i < item.instruction_count; i++ ) {

			const cil::instruction& ins = state.code_items [ static_cast < size_t > ( item.first_instruction + i ) ];

			if ( i == item.instruction_count - 1 )
				frame.exit_address = ins.address;

			run_instruction ( state, ins, frame );

			if ( state.failed )
				return false;

		}

		const il_block& done = state.blocks [ static_cast < size_t > ( current ) ];

		if ( frame.exit == exit_kind::NONE ) {

			frame.exit = done.exit == exit_kind::FALL ? exit_kind::FALL : done.exit;

			if ( frame.exit == exit_kind::FALL )
				frame.taken = done.taken;

		}

		if ( frame.exit == exit_kind::JUMP || frame.exit == exit_kind::LEAVE )
			frame.taken = frame.taken < 0 ? done.taken : frame.taken;

		if ( frame.exit != exit_kind::BRANCH || !try_fold ( state, frame, counts, depth ) )
			return true;

		int32_t join = frame.taken;

		if ( join < 0 || join == block )
			return true;

		const il_block& next = state.blocks [ static_cast < size_t > ( join ) ];

		if ( next.simulated || next.entry_depth >= 0 || next.scope != state.blocks [ static_cast < size_t > ( block ) ].scope || !join_owned ( state, frame, join ) )
			return true;

		bool owned = false;

		for ( int32_t k = 0; k < frame.absorbed.count ( ); k++ ) {

			if ( frame.absorbed [ static_cast < size_t > ( k ) ] == join )
				owned = true;

		}

		if ( owned )
			return true;

		frame.absorbed.push ( join );
		frame.exit = exit_kind::NONE;
		frame.taken = -1;
		frame.fall = -1;
		frame.condition = -1;
		current = join;

	}

	return true;

}

bool decompiler::managed::fold_arm ( method_state& state, int32_t arm, const base::list < int32_t >& entry, int32_t keep, int32_t home, const base::list < int32_t >& counts, int32_t depth, int32_t& value, int32_t& join, base::list < int32_t >& absorbed ) {

	if ( arm < 0 || depth > 12 )
		return false;

	const il_block& item = state.blocks [ static_cast < size_t > ( arm ) ];

	if ( item.simulated || item.entry_depth >= 0 || counts [ static_cast < size_t > ( arm ) ] != 1 || item.scope != state.blocks [ static_cast < size_t > ( home ) ].scope )
		return false;

	stack_frame trial;

	trial.values = entry;

	if ( !run_block ( state, arm, trial, counts, depth + 1 ) ) {

		state.failed = false;

		return false;

	}

	if ( !trial.steps.empty ( ) || ( trial.exit != exit_kind::FALL && trial.exit != exit_kind::JUMP ) || trial.values.count ( ) != keep + 1 )
		return false;

	for ( int32_t i = 0; i < keep; i++ ) {

		if ( trial.values [ static_cast < size_t > ( i ) ] != entry [ static_cast < size_t > ( i ) ] )
			return false;

	}

	value = trial.values.back ( );
	join = trial.taken;
	absorbed.push ( arm );

	for ( int32_t extra : trial.absorbed )
		absorbed.push ( extra );

	return join >= 0;

}

bool decompiler::managed::try_fold ( method_state& state, stack_frame& frame, const base::list < int32_t >& counts, int32_t depth ) {

	int32_t taken = frame.taken;
	int32_t fall = frame.fall;
	int32_t saved_temps = state.temps.count ( );
	int32_t yes = -1;
	int32_t no = -1;
	int32_t join_yes = -1;
	int32_t join_no = -1;
	base::list < int32_t > absorbed;

	if ( taken < 0 || fall < 0 || taken == fall )
		return false;

	if ( fold_arm ( state, taken, frame.values, frame.values.count ( ), frame.home, counts, depth, yes, join_yes, absorbed ) && fold_arm ( state, fall, frame.values, frame.values.count ( ), frame.home, counts, depth, no, join_no, absorbed ) && join_yes == join_no ) {

		int32_t merged = make_ternary ( state, frame.condition, yes, no );

		for ( int32_t extra : absorbed )
			frame.absorbed.push ( extra );

		frame.values.push ( merged );
		frame.exit = exit_kind::JUMP;
		frame.taken = join_yes;
		frame.fall = -1;
		frame.condition = -1;

		return true;

	}

	state.temps.resize ( static_cast < size_t > ( saved_temps ) );
	absorbed.clear ( );

	if ( frame.values.empty ( ) )
		return false;

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t arm = side == 0 ? fall : taken;
		int32_t direct = side == 0 ? taken : fall;
		int32_t other = -1;
		int32_t join = -1;
		const il_block& probe = state.blocks [ static_cast < size_t > ( arm ) ];

		if ( probe.instruction_count < 1 || state.code_items [ static_cast < size_t > ( probe.first_instruction ) ].code != 0x26 )
			continue;

		base::list < int32_t > entry = frame.values;

		if ( !fold_arm ( state, arm, entry, entry.count ( ) - 1, frame.home, counts, depth, other, join, absorbed ) || join != direct ) {

			state.temps.resize ( static_cast < size_t > ( saved_temps ) );
			absorbed.clear ( );

			continue;

		}

		int32_t top = frame.values.back ( );
		int32_t condition = side == 0 ? frame.condition : negate ( state, frame.condition );
		int32_t merged = make_ternary ( state, condition, top, other );

		for ( int32_t extra : absorbed )
			frame.absorbed.push ( extra );

		frame.values.pop ( );
		frame.values.push ( merged );
		frame.exit = exit_kind::JUMP;
		frame.taken = direct;
		frame.fall = -1;
		frame.condition = -1;

		return true;

	}

	return false;

}

void decompiler::managed::run_instruction ( method_state& state, const cil::instruction& ins, stack_frame& frame ) {

	uint16_t code = ins.code;
	uint64_t address = ins.address;

	auto push_const = [ & ] ( int64_t value, value_kind kind ) {

		push_value ( frame, add_constant ( state, value, kind ) );

	};

	auto store_local = [ & ] ( node_kind kind, int64_t index ) {

		int32_t value = pop_value ( state, frame );
		int32_t target = make_store_target ( state, kind, index );

		value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );
		emit_step ( state, frame, step_kind::STORE, target, value, address );

	};

	auto address_of = [ & ] ( int32_t inner ) {

		int32_t made = add_node ( state, node_kind::ADDRESS );

		state.nodes [ static_cast < size_t > ( made ) ].a = inner;
		state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::BYREF );
		push_value ( frame, made );

	};

	auto binary = [ & ] ( op_kind op, bool unsigned_op ) {

		int32_t b = pop_value ( state, frame );
		int32_t a = pop_value ( state, frame );
		int32_t made = make_binary ( state, op, a, b, unsigned_op );

		if ( code >= 0xD6 && code <= 0xDB && state.nodes [ static_cast < size_t > ( made ) ].kind == node_kind::BINARY )
			state.nodes [ static_cast < size_t > ( made ) ].flags |= node_checked;

		push_value ( frame, made );

	};

	auto compare = [ & ] ( op_kind op, bool unsigned_op ) {

		int32_t b = pop_value ( state, frame );
		int32_t a = pop_value ( state, frame );

		return make_compare ( state, op, a, b, unsigned_op );

	};

	auto branch = [ & ] ( int32_t condition ) {

		frame.exit = exit_kind::BRANCH;
		frame.condition = condition;
		frame.taken = block_of ( state, static_cast < uint32_t > ( ins.target ( ) - state.code ) );
		frame.fall = block_of ( state, static_cast < uint32_t > ( ins.next ( ) - state.code ) );

	};

	auto convert = [ & ] ( value_kind kind, bool unsigned_source, bool checked ) {

		int32_t a = pop_value ( state, frame );

		push_value ( frame, make_convert ( state, a, kind, unsigned_source, checked ) );

	};

	auto typed = [ & ] ( node_kind kind, int32_t a ) {

		int32_t made = add_node ( state, kind );
		il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

		item.a = a;
		item.token = ins.token;
		item.type = token_type ( state, ins.token, -1 );

		return made;

	};

	auto deref = [ & ] ( int32_t pointer, value_kind kind ) {

		int32_t made = add_node ( state, node_kind::DEREF );
		sig_type pointed = pointed_type ( state, state.nodes [ static_cast < size_t > ( pointer ) ].type );

		state.nodes [ static_cast < size_t > ( made ) ].a = pointer;
		state.nodes [ static_cast < size_t > ( made ) ].type = kind != value_kind::UNKNOWN ? kind_type ( kind ) : pointed;

		if ( kind == value_kind::UNKNOWN && state.nodes [ static_cast < size_t > ( pointer ) ].kind == node_kind::ADDRESS )
			state.nodes [ static_cast < size_t > ( made ) ].type = state.nodes [ static_cast < size_t > ( state.nodes [ static_cast < size_t > ( pointer ) ].a ) ].type;

		return made;

	};

	auto element = [ & ] ( int32_t array, int32_t index, value_kind kind, uint32_t token ) {

		sig_type type;

		if ( token )
			type = token_type ( state, token, -1 );
		else if ( kind != value_kind::UNKNOWN )
			type = kind_type ( kind );
		else {

			const il_node& owner = state.nodes [ static_cast < size_t > ( array ) ];

			if ( owner.type.at )
				type = element_type ( state, owner.type );
			else if ( owner.kind == node_kind::NEW_ARRAY && owner.token )
				type = token_type ( state, owner.token, -1 );
			else
				type = kind_type ( value_kind::OBJECT );

		}

		if ( kind != value_kind::UNKNOWN && !token ) {

			const il_node& owner = state.nodes [ static_cast < size_t > ( array ) ];
			sig_type declared = owner.type.at ? element_type ( state, owner.type ) : ( owner.kind == node_kind::NEW_ARRAY && owner.token ? token_type ( state, owner.token, -1 ) : sig_type ( ) );

			if ( declared.kind == kind || ( declared.kind == value_kind::BOOL && kind == value_kind::INT8 ) || ( declared.kind == value_kind::CHAR && kind == value_kind::UINT16 ) || enum_type ( state, declared ) )
				type = declared;

		}

		int32_t made = add_node ( state, node_kind::ELEMENT );

		state.nodes [ static_cast < size_t > ( made ) ].a = array;
		state.nodes [ static_cast < size_t > ( made ) ].b = index;
		state.nodes [ static_cast < size_t > ( made ) ].type = type;

		return made;

	};

	auto load_element = [ & ] ( value_kind kind, uint32_t token ) {

		int32_t index = pop_value ( state, frame );
		int32_t array = pop_value ( state, frame );

		push_value ( frame, element ( array, index, kind, token ) );

	};

	auto store_element = [ & ] ( value_kind kind, uint32_t token ) {

		int32_t value = pop_value ( state, frame );
		int32_t index = pop_value ( state, frame );
		int32_t array = pop_value ( state, frame );
		int32_t target = element ( array, index, kind, token );

		value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );

		il_node& owner = state.nodes [ static_cast < size_t > ( array ) ];

		if ( owner.kind == node_kind::NEW_ARRAY && ( owner.flags & node_shared ) && shared_on_top ( frame, state, array ) && state.nodes [ static_cast < size_t > ( index ) ].kind == node_kind::INT ) {

			int32_t have = 0;

			for ( int32_t at = owner.c; at >= 0; at = state.nodes [ static_cast < size_t > ( at ) ].b )
				have++;

			if ( state.nodes [ static_cast < size_t > ( index ) ].value == have && add_initializer ( state, frame, array, make_element ( state, nullptr, 0, value, 0 ) ) )
				return;

		}

		emit_step ( state, frame, step_kind::STORE, target, value, address );

	};

	auto load_indirect = [ & ] ( value_kind kind ) {

		int32_t pointer = pop_value ( state, frame );

		push_value ( frame, deref ( pointer, kind ) );

	};

	auto store_indirect = [ & ] ( value_kind kind ) {

		int32_t value = pop_value ( state, frame );
		int32_t pointer = pop_value ( state, frame );
		int32_t target = deref ( pointer, kind );

		value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );
		emit_step ( state, frame, step_kind::STORE, target, value, address );

	};

	auto field_node = [ & ] ( bool is_static, int32_t owner ) {

		member_ref member;
		int32_t made = add_node ( state, is_static ? node_kind::STATIC_FIELD : node_kind::FIELD );

		resolve_member ( state, ins.token, member );

		sig_type type = member_field_type ( state, member );
		il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

		item.a = owner;
		item.token = ins.token;
		item.member = member;
		item.name = member.name;
		item.type = type;
		item.target = member_address ( state, member );

		return made;

	};

	switch ( code ) {

		case 0x00:
		case 0x01:
		case 0xFE12:
		case 0xFE13:
		case 0xFE14:
		case 0xFE16:
		case 0xFE19:
		case 0xFE1E:
		case 0xC3:
			break;

		case 0x02:
		case 0x03:
		case 0x04:
		case 0x05:
			push_value ( frame, make_load ( state, node_kind::ARG, code - 0x02 ) );
			break;

		case 0x06:
		case 0x07:
		case 0x08:
		case 0x09:
			push_value ( frame, make_load ( state, node_kind::LOCAL, code - 0x06 ) );
			break;

		case 0x0A:
		case 0x0B:
		case 0x0C:
		case 0x0D:
			store_local ( node_kind::LOCAL, code - 0x0A );
			break;

		case 0x0E:
		case 0xFE09:
			push_value ( frame, make_load ( state, node_kind::ARG, ins.value ) );
			break;

		case 0x0F:
		case 0xFE0A:
			address_of ( make_load ( state, node_kind::ARG, ins.value ) );
			break;

		case 0x10:
		case 0xFE0B:
			store_local ( node_kind::ARG, ins.value );
			break;

		case 0x11:
		case 0xFE0C:
			push_value ( frame, make_load ( state, node_kind::LOCAL, ins.value ) );
			break;

		case 0x12:
		case 0xFE0D:
			address_of ( make_load ( state, node_kind::LOCAL, ins.value ) );
			break;

		case 0x13:
		case 0xFE0E:
			store_local ( node_kind::LOCAL, ins.value );
			break;

		case 0x14: {

			int32_t made = add_node ( state, node_kind::NULL_REF );

			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::NULL_VALUE );
			push_value ( frame, made );

			break;

		}

		case 0x15:
		case 0x16:
		case 0x17:
		case 0x18:
		case 0x19:
		case 0x1A:
		case 0x1B:
		case 0x1C:
		case 0x1D:
		case 0x1E:
			push_const ( static_cast < int64_t > ( code ) - 0x16, value_kind::INT32 );
			break;

		case 0x1F:
		case 0x20:
			push_const ( ins.value, value_kind::INT32 );
			break;

		case 0x21:
			push_const ( ins.value, value_kind::INT64 );
			break;

		case 0x22:
		case 0x23: {

			int32_t made = add_node ( state, code == 0x22 ? node_kind::FLOAT : node_kind::REAL );

			state.nodes [ static_cast < size_t > ( made ) ].real = ins.real;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( code == 0x22 ? value_kind::FLOAT32 : value_kind::FLOAT64 );
			push_value ( frame, made );

			break;

		}

		case 0x25: {

			int32_t value = pop_value ( state, frame );
			node_kind kind = state.nodes [ static_cast < size_t > ( value ) ].kind;

			if ( pure_node ( state, value ) || cache_field ( state, state.nodes [ static_cast < size_t > ( value ) ] ) ) {

				push_value ( frame, value );
				push_value ( frame, value );

			} else if ( kind == node_kind::NEW_OBJECT || kind == node_kind::NEW_ARRAY ) {

				state.nodes [ static_cast < size_t > ( value ) ].flags |= node_shared;
				push_value ( frame, value );
				push_value ( frame, value );

			} else {

				int32_t temp = new_temp ( state, state.nodes [ static_cast < size_t > ( value ) ].type );

				emit_step ( state, frame, step_kind::STORE, make_load ( state, node_kind::TEMP, temp ), value, address );
				push_value ( frame, make_load ( state, node_kind::TEMP, temp ) );
				push_value ( frame, make_load ( state, node_kind::TEMP, temp ) );

			}

			break;

		}

		case 0x26: {

			int32_t value = pop_value ( state, frame );
			bool kept = false;

			for ( int32_t other : frame.values ) {

				if ( other == value )
					kept = true;

			}

			if ( !kept && !pure_node ( state, value ) && !cache_field ( state, state.nodes [ static_cast < size_t > ( value ) ] ) )
				emit_step ( state, frame, step_kind::EXPRESSION, -1, value, address );

			break;

		}

		case 0x27:
			frame.exit = exit_kind::RETURN;
			break;

		case 0x28:
		case 0x6F:
			lower_call ( state, ins, frame, code == 0x6F );
			break;

		case 0x29: {

			method_shape shape;
			const uint8_t* at = nullptr;
			uint32_t length = 0;
			int32_t pointer = pop_value ( state, frame );
			int32_t made = add_node ( state, node_kind::CALL_INDIRECT );

			if ( state.source->blob ( state.source->cell ( loader::clr::table::STANDALONE_SIG, ins.token & 0xFFFFFF, 0 ), at, length ) )
				read_shape_at ( state, at, at + length, -1, shape );

			base::list < int32_t > args;

			for ( int32_t i = 0; i < shape.count; i++ )
				args.insert ( 0, pop_value ( state, frame ) );

			if ( shape.has_this && !shape.explicit_this )
				args.insert ( 0, pop_value ( state, frame ) );

			state.nodes [ static_cast < size_t > ( made ) ].a = pointer;
			state.nodes [ static_cast < size_t > ( made ) ].first = state.arguments.count ( );
			state.nodes [ static_cast < size_t > ( made ) ].count = args.count ( );
			state.nodes [ static_cast < size_t > ( made ) ].type = shape.result;

			for ( int32_t value : args )
				state.arguments.push ( value );

			if ( shape.result.kind == value_kind::NOTHING )
				emit_step ( state, frame, step_kind::EXPRESSION, -1, made, address );
			else
				push_value ( frame, made );

			break;

		}

		case 0x2A:

			frame.exit = exit_kind::RETURN;

			if ( state.result.kind != value_kind::NOTHING && !frame.values.empty ( ) )
				frame.value = coerce ( state, pop_value ( state, frame ), state.result );

			break;

		case 0x2B:
		case 0x38:
			frame.exit = exit_kind::JUMP;
			frame.taken = block_of ( state, static_cast < uint32_t > ( ins.target ( ) - state.code ) );
			break;

		case 0x2C:
		case 0x39:
			branch ( negate ( state, make_truth ( state, pop_value ( state, frame ) ) ) );
			break;

		case 0x2D:
		case 0x3A:
			branch ( make_truth ( state, pop_value ( state, frame ) ) );
			break;

		case 0x2E:
		case 0x3B:
			branch ( compare ( op_kind::EQ, false ) );
			break;

		case 0x2F:
		case 0x3C:
			branch ( compare ( op_kind::GE, false ) );
			break;

		case 0x30:
		case 0x3D:
			branch ( compare ( op_kind::GT, false ) );
			break;

		case 0x31:
		case 0x3E:
			branch ( compare ( op_kind::LE, false ) );
			break;

		case 0x32:
		case 0x3F:
			branch ( compare ( op_kind::LT, false ) );
			break;

		case 0x33:
		case 0x40:
			branch ( compare ( op_kind::NE, true ) );
			break;

		case 0x34:
		case 0x41:
			branch ( compare ( op_kind::GE, true ) );
			break;

		case 0x35:
		case 0x42:
			branch ( compare ( op_kind::GT, true ) );
			break;

		case 0x36:
		case 0x43:
			branch ( compare ( op_kind::LE, true ) );
			break;

		case 0x37:
		case 0x44:
			branch ( compare ( op_kind::LT, true ) );
			break;

		case 0x45:

			frame.exit = exit_kind::SWITCH;
			frame.value = pop_value ( state, frame );
			frame.fall = block_of ( state, static_cast < uint32_t > ( ins.next ( ) - state.code ) );

			for ( uint32_t k = 0; k < ins.cases; k++ )
				frame.cases.push ( block_of ( state, static_cast < uint32_t > ( ins.case_target ( k ) - state.code ) ) );

			break;

		case 0x46:
			load_indirect ( value_kind::INT8 );
			break;

		case 0x47:
			load_indirect ( value_kind::UINT8 );
			break;

		case 0x48:
			load_indirect ( value_kind::INT16 );
			break;

		case 0x49:
			load_indirect ( value_kind::UINT16 );
			break;

		case 0x4A:
			load_indirect ( value_kind::INT32 );
			break;

		case 0x4B:
			load_indirect ( value_kind::UINT32 );
			break;

		case 0x4C:
			load_indirect ( value_kind::INT64 );
			break;

		case 0x4D:
			load_indirect ( value_kind::NATIVE );
			break;

		case 0x4E:
			load_indirect ( value_kind::FLOAT32 );
			break;

		case 0x4F:
			load_indirect ( value_kind::FLOAT64 );
			break;

		case 0x50:
			load_indirect ( value_kind::UNKNOWN );
			break;

		case 0x51:
			store_indirect ( value_kind::UNKNOWN );
			break;

		case 0x52:
			store_indirect ( value_kind::INT8 );
			break;

		case 0x53:
			store_indirect ( value_kind::INT16 );
			break;

		case 0x54:
			store_indirect ( value_kind::INT32 );
			break;

		case 0x55:
			store_indirect ( value_kind::INT64 );
			break;

		case 0x56:
			store_indirect ( value_kind::FLOAT32 );
			break;

		case 0x57:
			store_indirect ( value_kind::FLOAT64 );
			break;

		case 0xDF:
			store_indirect ( value_kind::NATIVE );
			break;

		case 0x58:
		case 0xD6:
			binary ( op_kind::ADD, false );
			break;

		case 0xD7:
			binary ( op_kind::ADD, true );
			break;

		case 0x59:
		case 0xDA:
			binary ( op_kind::SUB, false );
			break;

		case 0xDB:
			binary ( op_kind::SUB, true );
			break;

		case 0x5A:
		case 0xD8:
			binary ( op_kind::MUL, false );
			break;

		case 0xD9:
			binary ( op_kind::MUL, true );
			break;

		case 0x5B:
			binary ( op_kind::DIV, false );
			break;

		case 0x5C:
			binary ( op_kind::DIV, true );
			break;

		case 0x5D:
			binary ( op_kind::REM, false );
			break;

		case 0x5E:
			binary ( op_kind::REM, true );
			break;

		case 0x5F:
			binary ( op_kind::AND, false );
			break;

		case 0x60:
			binary ( op_kind::OR, false );
			break;

		case 0x61:
			binary ( op_kind::XOR, false );
			break;

		case 0x62:
			binary ( op_kind::SHL, false );
			break;

		case 0x63:
			binary ( op_kind::SHR, false );
			break;

		case 0x64:
			binary ( op_kind::SHR, true );
			break;

		case 0x65:
			push_value ( frame, make_unary ( state, op_kind::NEG, pop_value ( state, frame ) ) );
			break;

		case 0x66:
			push_value ( frame, make_unary ( state, op_kind::NOT, pop_value ( state, frame ) ) );
			break;

		case 0x67:
		case 0xB3:
			convert ( value_kind::INT8, false, code == 0xB3 );
			break;

		case 0x68:
		case 0xB5:
			convert ( value_kind::INT16, false, code == 0xB5 );
			break;

		case 0x69:
		case 0xB7:
			convert ( value_kind::INT32, false, code == 0xB7 );
			break;

		case 0x6A:
		case 0xB9:
			convert ( value_kind::INT64, false, code == 0xB9 );
			break;

		case 0x6B:
			convert ( value_kind::FLOAT32, false, false );
			break;

		case 0x6C:
			convert ( value_kind::FLOAT64, false, false );
			break;

		case 0x76:
			convert ( value_kind::FLOAT64, true, false );
			break;

		case 0x6D:
		case 0xB8:
			convert ( value_kind::UINT32, false, code == 0xB8 );
			break;

		case 0x6E:
		case 0xBA:
			convert ( value_kind::UINT64, true, code == 0xBA );
			break;

		case 0xD1:
		case 0xB6:
			convert ( value_kind::UINT16, false, code == 0xB6 );
			break;

		case 0xD2:
		case 0xB4:
			convert ( value_kind::UINT8, false, code == 0xB4 );
			break;

		case 0xD3:
		case 0xD4:
			convert ( value_kind::NATIVE, false, code == 0xD4 );
			break;

		case 0xE0:
		case 0xD5:
			convert ( value_kind::UNATIVE, false, code == 0xD5 );
			break;

		case 0x82:
			convert ( value_kind::INT8, true, true );
			break;

		case 0x83:
			convert ( value_kind::INT16, true, true );
			break;

		case 0x84:
			convert ( value_kind::INT32, true, true );
			break;

		case 0x85:
			convert ( value_kind::INT64, true, true );
			break;

		case 0x86:
			convert ( value_kind::UINT8, true, true );
			break;

		case 0x87:
			convert ( value_kind::UINT16, true, true );
			break;

		case 0x88:
			convert ( value_kind::UINT32, true, true );
			break;

		case 0x89:
			convert ( value_kind::UINT64, true, true );
			break;

		case 0x8A:
			convert ( value_kind::NATIVE, true, true );
			break;

		case 0x8B:
			convert ( value_kind::UNATIVE, true, true );
			break;

		case 0x70: {

			int32_t from = pop_value ( state, frame );
			int32_t to = pop_value ( state, frame );
			int32_t target = deref ( to, value_kind::UNKNOWN );

			emit_step ( state, frame, step_kind::STORE, target, deref ( from, value_kind::UNKNOWN ), address );

			break;

		}

		case 0x71: {

			int32_t pointer = pop_value ( state, frame );
			int32_t made = deref ( pointer, value_kind::UNKNOWN );

			state.nodes [ static_cast < size_t > ( made ) ].type = token_type ( state, ins.token, -1 );
			push_value ( frame, made );

			break;

		}

		case 0x81: {

			int32_t value = pop_value ( state, frame );
			int32_t pointer = pop_value ( state, frame );
			int32_t target = deref ( pointer, value_kind::UNKNOWN );

			state.nodes [ static_cast < size_t > ( target ) ].type = token_type ( state, ins.token, -1 );
			value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );
			emit_step ( state, frame, step_kind::STORE, target, value, address );

			break;

		}

		case 0x72: {

			int32_t made = add_node ( state, node_kind::STRING );

			state.nodes [ static_cast < size_t > ( made ) ].token = ins.token;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::STRING );
			push_value ( frame, made );

			break;

		}

		case 0x73:
			lower_new ( state, ins, frame );
			break;

		case 0x74:
		case 0xA5:
		case 0x79:
			push_value ( frame, typed ( node_kind::CAST, pop_value ( state, frame ) ) );
			break;

		case 0x75:
			push_value ( frame, typed ( node_kind::AS, pop_value ( state, frame ) ) );
			break;

		case 0x7A:
			frame.exit = exit_kind::THROW;
			frame.value = pop_value ( state, frame );
			break;

		case 0x7B: {

			int32_t owner = pop_value ( state, frame );

			push_value ( frame, field_node ( false, owner ) );

			break;

		}

		case 0x7C: {

			int32_t owner = pop_value ( state, frame );

			address_of ( field_node ( false, owner ) );

			break;

		}

		case 0x7D: {

			int32_t value = pop_value ( state, frame );
			int32_t owner = pop_value ( state, frame );
			int32_t target = field_node ( false, owner );

			value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );

			if ( ( state.nodes [ static_cast < size_t > ( owner ) ].flags & node_shared ) && state.nodes [ static_cast < size_t > ( owner ) ].kind == node_kind::NEW_OBJECT && shared_on_top ( frame, state, owner ) && add_initializer ( state, frame, owner, make_element ( state, state.nodes [ static_cast < size_t > ( target ) ].name, 0, value, ins.token ) ) )
				break;

			emit_step ( state, frame, step_kind::STORE, target, value, address );

			break;

		}

		case 0x7E:
			push_value ( frame, field_node ( true, -1 ) );
			break;

		case 0x7F:
			address_of ( field_node ( true, -1 ) );
			break;

		case 0x80: {

			int32_t value = pop_value ( state, frame );
			int32_t target = field_node ( true, -1 );

			value = coerce ( state, value, state.nodes [ static_cast < size_t > ( target ) ].type );

			if ( cache_field ( state, state.nodes [ static_cast < size_t > ( target ) ] ) && state.nodes [ static_cast < size_t > ( value ) ].kind == node_kind::NEW_OBJECT && state.nodes [ static_cast < size_t > ( value ) ].shape == call_shape::DELEGATE ) {

				state.nodes [ static_cast < size_t > ( value ) ].flags &= static_cast < uint8_t > ( ~node_shared );

				break;

			}

			emit_step ( state, frame, step_kind::STORE, target, value, address );

			break;

		}

		case 0x8C: {

			int32_t value = pop_value ( state, frame );
			int32_t made = add_node ( state, node_kind::BOX );
			sig_type boxed = token_type ( state, ins.token, -1 );

			value = coerce ( state, value, boxed );
			state.nodes [ static_cast < size_t > ( made ) ].a = value;
			state.nodes [ static_cast < size_t > ( made ) ].token = ins.token;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::OBJECT );
			push_value ( frame, made );

			break;

		}

		case 0x8D: {

			int32_t count = pop_value ( state, frame );
			int32_t made = add_node ( state, node_kind::NEW_ARRAY );
			il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

			item.a = count;
			item.token = ins.token;
			item.type.kind = value_kind::ARRAY;
			push_value ( frame, made );

			break;

		}

		case 0x8E: {

			int32_t array = pop_value ( state, frame );
			int32_t made = add_node ( state, node_kind::LENGTH );

			state.nodes [ static_cast < size_t > ( made ) ].a = array;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::INT32 );
			push_value ( frame, made );

			break;

		}

		case 0x8F: {

			int32_t index = pop_value ( state, frame );
			int32_t array = pop_value ( state, frame );

			address_of ( element ( array, index, value_kind::UNKNOWN, ins.token ) );

			break;

		}

		case 0x90:
			load_element ( value_kind::INT8, 0 );
			break;

		case 0x91:
			load_element ( value_kind::UINT8, 0 );
			break;

		case 0x92:
			load_element ( value_kind::INT16, 0 );
			break;

		case 0x93:
			load_element ( value_kind::UINT16, 0 );
			break;

		case 0x94:
			load_element ( value_kind::INT32, 0 );
			break;

		case 0x95:
			load_element ( value_kind::UINT32, 0 );
			break;

		case 0x96:
			load_element ( value_kind::INT64, 0 );
			break;

		case 0x97:
			load_element ( value_kind::NATIVE, 0 );
			break;

		case 0x98:
			load_element ( value_kind::FLOAT32, 0 );
			break;

		case 0x99:
			load_element ( value_kind::FLOAT64, 0 );
			break;

		case 0x9A:
			load_element ( value_kind::UNKNOWN, 0 );
			break;

		case 0xA3:
			load_element ( value_kind::UNKNOWN, ins.token );
			break;

		case 0x9B:
			store_element ( value_kind::NATIVE, 0 );
			break;

		case 0x9C:
			store_element ( value_kind::INT8, 0 );
			break;

		case 0x9D:
			store_element ( value_kind::INT16, 0 );
			break;

		case 0x9E:
			store_element ( value_kind::INT32, 0 );
			break;

		case 0x9F:
			store_element ( value_kind::INT64, 0 );
			break;

		case 0xA0:
			store_element ( value_kind::FLOAT32, 0 );
			break;

		case 0xA1:
			store_element ( value_kind::FLOAT64, 0 );
			break;

		case 0xA2:
			store_element ( value_kind::UNKNOWN, 0 );
			break;

		case 0xA4:
			store_element ( value_kind::UNKNOWN, ins.token );
			break;

		case 0xC2:
		case 0xC6:
		case 0xFE1D: {

			int32_t made = add_node ( state, node_kind::INTRINSIC );
			il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

			item.name = code == 0xC2 ? "__refvalue" : ( code == 0xC6 ? "__makeref" : "__reftype" );
			item.first = state.arguments.count ( );
			item.count = 1;
			item.type = code == 0xFE1D ? kind_type ( value_kind::OBJECT ) : ( code == 0xC6 ? kind_type ( value_kind::TYPED_REFERENCE ) : token_type ( state, ins.token, -1 ) );
			state.arguments.push ( pop_value ( state, frame ) );
			push_value ( frame, made );

			break;

		}

		case 0xD0: {

			uint32_t table = ins.token >> 24;
			int32_t made = add_node ( state, table == 0x01 || table == 0x02 || table == 0x1B ? node_kind::TYPE_OF : node_kind::TOKEN );

			state.nodes [ static_cast < size_t > ( made ) ].token = ins.token;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::VALUE );
			push_value ( frame, made );

			break;

		}

		case 0xDC:
			frame.exit = exit_kind::END_FINALLY;
			break;

		case 0xDD:
		case 0xDE:
			frame.values.clear ( );
			frame.exit = exit_kind::LEAVE;
			frame.taken = block_of ( state, static_cast < uint32_t > ( ins.target ( ) - state.code ) );
			break;

		case 0xFE00: {

			int32_t made = add_node ( state, node_kind::ARG_LIST );

			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::VALUE );
			push_value ( frame, made );

			break;

		}

		case 0xFE01:
			push_value ( frame, compare ( op_kind::EQ, false ) );
			break;

		case 0xFE02:
			push_value ( frame, compare ( op_kind::GT, false ) );
			break;

		case 0xFE03:
			push_value ( frame, compare ( op_kind::GT, true ) );
			break;

		case 0xFE04:
			push_value ( frame, compare ( op_kind::LT, false ) );
			break;

		case 0xFE05:
			push_value ( frame, compare ( op_kind::LT, true ) );
			break;

		case 0xFE06:
		case 0xFE07:
			lower_function ( state, ins, frame, code == 0xFE07 );
			break;

		case 0xFE0F: {

			int32_t size = pop_value ( state, frame );
			int32_t made = add_node ( state, node_kind::STACK_ALLOC );

			state.nodes [ static_cast < size_t > ( made ) ].a = size;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::POINTER );
			push_value ( frame, made );

			break;

		}

		case 0xFE11:
			frame.exit = exit_kind::END_FILTER;
			frame.value = make_truth ( state, pop_value ( state, frame ) );
			break;

		case 0xFE15: {

			int32_t pointer = pop_value ( state, frame );
			int32_t target = deref ( pointer, value_kind::UNKNOWN );
			int32_t made = add_node ( state, node_kind::DEFAULT );

			state.nodes [ static_cast < size_t > ( made ) ].token = ins.token;
			state.nodes [ static_cast < size_t > ( made ) ].type = token_type ( state, ins.token, -1 );
			state.nodes [ static_cast < size_t > ( target ) ].type = state.nodes [ static_cast < size_t > ( made ) ].type;
			emit_step ( state, frame, step_kind::STORE, target, made, address );

			break;

		}

		case 0xFE17:
		case 0xFE18: {

			int32_t made = add_node ( state, node_kind::INTRINSIC );
			int32_t c = pop_value ( state, frame );
			int32_t b = pop_value ( state, frame );
			int32_t a = pop_value ( state, frame );
			il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

			item.name = code == 0xFE17 ? "__cpblk" : "__initblk";
			item.first = state.arguments.count ( );
			item.count = 3;
			item.type = kind_type ( value_kind::NOTHING );
			state.arguments.push ( a );
			state.arguments.push ( b );
			state.arguments.push ( c );
			emit_step ( state, frame, step_kind::EXPRESSION, -1, made, address );

			break;

		}

		case 0xFE1A:
			frame.exit = exit_kind::RETHROW;
			break;

		case 0xFE1C: {

			int32_t made = add_node ( state, node_kind::SIZE_OF );

			state.nodes [ static_cast < size_t > ( made ) ].token = ins.token;
			state.nodes [ static_cast < size_t > ( made ) ].type = kind_type ( value_kind::INT32 );
			push_value ( frame, made );

			break;

		}

		default:
			state.failed = true;
			break;

	}

}

bool decompiler::managed::simulate ( method_state& state ) {

	base::list < int32_t > counts;
	base::list < int32_t > work;

	raw_predecessors ( state, counts );

	if ( state.blocks.empty ( ) )
		return false;

	state.blocks [ 0 ].entry_depth = 0;
	work.push ( 0 );

	for ( int32_t s = state.scopes.count ( ) - 1; s >= 1; s-- ) {

		const il_scope& scope = state.scopes [ static_cast < size_t > ( s ) ];

		if ( scope.entry < 0 || scope.kind == scope_kind::TRY )
			continue;

		il_block& entry = state.blocks [ static_cast < size_t > ( scope.entry ) ];

		if ( scope.kind == scope_kind::CATCH || scope.kind == scope_kind::FILTER || ( scope.kind == scope_kind::FILTER_HANDLER && scope.filter >= 0 ) ) {

			int32_t made = add_node ( state, node_kind::CATCH_VALUE );

			state.nodes [ static_cast < size_t > ( made ) ].token = scope.catch_type;
			state.nodes [ static_cast < size_t > ( made ) ].type = scope.catch_type ? token_type ( state, scope.catch_type, -1 ) : kind_type ( value_kind::OBJECT );
			entry.entry_depth = 1;
			entry.entry_value = made;

		} else
			entry.entry_depth = 0;

		work.push ( scope.entry );

	}

	for ( int32_t guard = 0; !work.empty ( ) && guard < 1000000; guard++ ) {

		int32_t index = work.back ( );

		work.pop ( );

		il_block& item = state.blocks [ static_cast < size_t > ( index ) ];

		if ( item.simulated )
			continue;

		stack_frame frame;

		if ( item.entry_value >= 0 )
			frame.values.push ( item.entry_value );
		else {

			for ( int32_t i = 0; i < item.entry_depth; i++ )
				frame.values.push ( make_load ( state, node_kind::SLOT, item.first_slot + i ) );

		}

		state.blocks [ static_cast < size_t > ( index ) ].simulated = true;

		if ( !run_block ( state, index, frame, counts, 0 ) )
			return false;

		for ( int32_t extra : frame.absorbed ) {

			state.blocks [ static_cast < size_t > ( extra ) ].simulated = true;
			state.blocks [ static_cast < size_t > ( extra ) ].absorbed = true;

		}

		base::list < int32_t > next;

		if ( frame.exit == exit_kind::FALL || frame.exit == exit_kind::JUMP || frame.exit == exit_kind::LEAVE )
			next.push ( frame.taken );
		else if ( frame.exit == exit_kind::BRANCH ) {

			next.push ( frame.taken );
			next.push ( frame.fall );

		} else if ( frame.exit == exit_kind::SWITCH ) {

			for ( int32_t target : frame.cases )
				next.push ( target );

			next.push ( frame.fall );

		}

		if ( !frame.values.empty ( ) && frame.exit != exit_kind::LEAVE ) {

			int32_t shared = -1;

			for ( int32_t target : next ) {

				if ( target >= 0 && state.blocks [ static_cast < size_t > ( target ) ].entry_depth >= 0 && shared < 0 )
					shared = target;

			}

			if ( shared < 0 )
				shared = next.empty ( ) ? -1 : next [ 0 ];

			spill_stack ( state, frame, shared, frame.exit_address );

			for ( int32_t target : next ) {

				if ( target < 0 || target == shared )
					continue;

				il_block& other = state.blocks [ static_cast < size_t > ( target ) ];

				if ( other.entry_depth < 0 ) {

					other.entry_depth = state.blocks [ static_cast < size_t > ( shared ) ].entry_depth;
					other.first_slot = state.blocks [ static_cast < size_t > ( shared ) ].first_slot;

				} else if ( other.first_slot != state.blocks [ static_cast < size_t > ( shared ) ].first_slot )
					spill_stack ( state, frame, target, frame.exit_address );

			}

		}

		il_block& done = state.blocks [ static_cast < size_t > ( index ) ];

		done.steps = frame.steps;
		done.exit = frame.exit;
		done.condition = frame.condition;
		done.value = frame.value;
		done.taken = frame.taken;
		done.fall = frame.fall;
		done.cases = frame.cases;
		done.last_address = frame.exit_address;

		for ( int32_t target : next ) {

			if ( target < 0 )
				continue;

			il_block& other = state.blocks [ static_cast < size_t > ( target ) ];

			if ( other.entry_depth < 0 )
				other.entry_depth = 0;

			if ( !other.simulated )
				work.push ( target );

		}

	}

	return !state.failed;

}
