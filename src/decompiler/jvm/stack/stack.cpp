#include "decompiler/jvm/stack/stack.h"
#include "decompiler/jvm/lambdas/lambdas.h"
#include "decompiler/java/types/types.h"
#include "loader/jvm/names/names.h"

int32_t decompiler::jvm::new_temp ( java::method_state& state ) {

	int32_t made = state.storage_count++;

	state.temporary.push ( 1 );

	return made;

}

int32_t decompiler::jvm::read_storage ( java::method_state& state, int32_t storage, const java::java_type& type ) {

	return java::add_storage ( state, storage, type );

}

bool decompiler::jvm::reads_storage ( const java::method_state& state, int32_t tree, int32_t storage ) {

	if ( tree < 0 )
		return false;

	const java::node& item = java::node_at ( state, tree );

	if ( item.kind == java::node_kind::STORAGE )
		return item.value == storage;

	if ( reads_storage ( state, item.a, storage ) || reads_storage ( state, item.b, storage ) || reads_storage ( state, item.c, storage ) )
		return true;

	if ( item.kind == java::node_kind::ARRAY_LITERAL || item.kind == java::node_kind::CONCAT ) {

		if ( item.first >= 0 && item.first < state.groups.count ( ) ) {

			for ( int32_t part : state.groups [ static_cast < size_t > ( item.first ) ] ) {

				if ( reads_storage ( state, part, storage ) )
					return true;

			}

		}

		return false;

	}

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( reads_storage ( state, state.arguments [ static_cast < size_t > ( item.first + i ) ], storage ) )
			return true;

	}

	return false;

}

bool decompiler::jvm::needs_spill ( const java::method_state& state, int32_t tree, bool effects, int32_t stored ) {

	if ( tree < 0 || java::is_stable ( state, tree ) )
		return false;

	const java::node& item = java::node_at ( state, tree );

	if ( item.kind == java::node_kind::STORAGE )
		return stored >= 0 && item.value == stored;

	if ( stored >= 0 && reads_storage ( state, tree, stored ) )
		return true;

	if ( effects && ( java::has_effects ( state, tree ) || java::reads_memory ( state, tree ) ) )
		return true;

	return false;

}

int32_t decompiler::jvm::occurrences ( const jvm_sim& sim, int32_t tree ) {

	int32_t total = 0;

	for ( int32_t value : sim.stack )
		total += value == tree ? 1 : 0;

	return total;

}

int32_t decompiler::jvm::spill_value ( java::method_state& state, jvm_sim& sim, int32_t tree ) {

	java::java_type type = java::node_at ( state, tree ).type;
	int32_t temp = new_temp ( state );
	int32_t target = read_storage ( state, temp, type );
	java::step made;

	made.kind = java::step_kind::STORE;
	made.target = target;
	made.value = tree;
	made.address = sim.address;
	java::block_at ( state, sim.block ).steps.push ( made );

	for ( int32_t& value : sim.stack ) {

		if ( value == tree )
			value = read_storage ( state, temp, type );

	}

	return temp;

}

void decompiler::jvm::spill_stack ( java::method_state& state, jvm_sim& sim, bool effects, int32_t stored ) {

	for ( int32_t i = 0; i < sim.stack.count ( ); i++ ) {

		int32_t value = sim.stack [ static_cast < size_t > ( i ) ];

		if ( needs_spill ( state, value, effects, stored ) )
			spill_value ( state, sim, value );

	}

}

void decompiler::jvm::push_value ( jvm_sim& sim, int32_t tree ) {

	sim.stack.push ( tree );

}

int32_t decompiler::jvm::pop_raw ( java::method_state& state, jvm_sim& sim ) {

	if ( sim.stack.empty ( ) ) {

		state.failed = true;
		state.problem = L"the operand stack underflows";

		return java::add_int ( state, 0, java::type_kind::INT );

	}

	int32_t value = sim.stack.back ( );

	sim.stack.pop ( );

	return value;

}

int32_t decompiler::jvm::pop_value ( java::method_state& state, jvm_sim& sim ) {

	int32_t value = pop_raw ( state, sim );

	if ( java::is_stable ( state, value ) || java::node_at ( state, value ).kind == java::node_kind::STORAGE || !occurrences ( sim, value ) )
		return value;

	java::java_type type = java::node_at ( state, value ).type;
	int32_t temp = spill_value ( state, sim, value );

	return read_storage ( state, temp, type );

}

void decompiler::jvm::add_step ( java::method_state& state, jvm_sim& sim, java::step_kind kind, int32_t target, int32_t value ) {

	int32_t stored = -1;

	if ( kind == java::step_kind::STORE && target >= 0 && java::node_at ( state, target ).kind == java::node_kind::STORAGE )
		stored = static_cast < int32_t > ( java::node_at ( state, target ).value );

	bool effects = kind != java::step_kind::STORE || stored < 0 || java::has_effects ( state, value );

	spill_stack ( state, sim, effects, stored );

	java::step made;

	made.kind = kind;
	made.target = target;
	made.value = value;
	made.address = sim.address;
	java::block_at ( state, sim.block ).steps.push ( made );

}

void decompiler::jvm::store_local ( java::method_state& state, jvm_sim& sim, int32_t local, java::java_type type ) {

	int32_t value = pop_raw ( state, sim );
	bool shared = !java::is_stable ( state, value ) && java::node_at ( state, value ).kind != java::node_kind::STORAGE && occurrences ( sim, value ) > 0;

	if ( java::node_at ( state, value ).type.kind != java::type_kind::UNKNOWN && ( type.kind != java::type_kind::OBJECT || java::is_reference ( java::node_at ( state, value ).type ) ) )
		type = java::node_at ( state, value ).type;

	if ( shared ) {

		for ( int32_t& entry : sim.stack ) {

			if ( entry == value )
				entry = -2;

		}

	}

	int32_t target = read_storage ( state, local, type );

	add_step ( state, sim, java::step_kind::STORE, target, value );

	for ( int32_t& entry : sim.stack ) {

		if ( entry == -2 )
			entry = read_storage ( state, local, type );

	}

}

decompiler::java::java_type decompiler::jvm::load_type ( uint8_t code ) {

	switch ( code ) {

		case 0:
			return java::kind_type ( java::type_kind::INT );

		case 1:
			return java::kind_type ( java::type_kind::LONG );

		case 2:
			return java::kind_type ( java::type_kind::FLOAT );

		case 3:
			return java::kind_type ( java::type_kind::DOUBLE );

		default:
			return java::kind_type ( java::type_kind::UNKNOWN );

	}

}

decompiler::java::java_type decompiler::jvm::array_element ( java::method_state& state, uint8_t code, int32_t array ) {

	java::java_type type = array >= 0 ? java::node_at ( state, array ).type : java::java_type ( );

	if ( type.dims ) {

		java::java_type inner = java::element_type ( type );

		if ( code != 0x33 && code != 0x54 )
			return inner;

		if ( inner.kind == java::type_kind::BOOLEAN || inner.kind == java::type_kind::BYTE )
			return inner;

	}

	return default_type ( state, code );

}

decompiler::java::java_type decompiler::jvm::default_type ( java::method_state& state, uint8_t code ) {

	switch ( code ) {

		case 0x2E:
		case 0x4F:
			return java::kind_type ( java::type_kind::INT );

		case 0x2F:
		case 0x50:
			return java::kind_type ( java::type_kind::LONG );

		case 0x30:
		case 0x51:
			return java::kind_type ( java::type_kind::FLOAT );

		case 0x31:
		case 0x52:
			return java::kind_type ( java::type_kind::DOUBLE );

		case 0x33:
		case 0x54:
			return java::kind_type ( java::type_kind::BYTE );

		case 0x34:
		case 0x55:
			return java::kind_type ( java::type_kind::CHAR );

		case 0x35:
		case 0x56:
			return java::kind_type ( java::type_kind::SHORT );

		default:
			return java::object_type ( state, L"java.lang.Object" );

	}

}

int32_t decompiler::jvm::default_value ( java::method_state& state, const java::java_type& type ) {

	if ( java::is_reference ( type ) ) {

		int32_t made = java::add_node ( state, java::node_kind::NULL_REF );

		java::node_at ( state, made ).type = type;

		return made;

	}

	if ( type.kind == java::type_kind::LONG )
		return java::add_int ( state, 0, java::type_kind::LONG );

	if ( type.kind == java::type_kind::FLOAT || type.kind == java::type_kind::DOUBLE ) {

		int32_t made = java::add_node ( state, type.kind == java::type_kind::FLOAT ? java::node_kind::FLOAT : java::node_kind::DOUBLE );

		java::node_at ( state, made ).type = type;

		return made;

	}

	return java::add_int ( state, 0, type.kind == java::type_kind::UNKNOWN ? java::type_kind::INT : type.kind );

}

void decompiler::jvm::store_element ( java::method_state& state, jvm_sim& sim, uint8_t code ) {

	int32_t value = pop_value ( state, sim );
	int32_t index = pop_value ( state, sim );
	int32_t array = pop_raw ( state, sim );
	java::node& target_array = java::node_at ( state, array );
	bool shared = occurrences ( sim, array ) > 0;
	bool literal = target_array.kind == java::node_kind::NEW_ARRAY || target_array.kind == java::node_kind::ARRAY_LITERAL;

	if ( shared && literal && java::node_at ( state, index ).kind == java::node_kind::INT ) {

		int64_t at = java::node_at ( state, index ).value;

		if ( target_array.kind == java::node_kind::NEW_ARRAY && target_array.count == 1 && target_array.type.dims == 1 ) {

			int32_t size = state.arguments [ static_cast < size_t > ( target_array.first ) ];

			if ( java::node_at ( state, size ).kind == java::node_kind::INT && java::node_at ( state, size ).value >= 0 && java::node_at ( state, size ).value <= 4096 ) {

				int64_t total = java::node_at ( state, size ).value;
				java::java_type inner = java::element_type ( java::node_at ( state, array ).type );
				base::list < int32_t > parts;

				for ( int64_t k = 0; k < total; k++ )
					parts.push ( default_value ( state, inner ) );

				state.groups.push ( parts );
				java::node_at ( state, array ).kind = java::node_kind::ARRAY_LITERAL;
				java::node_at ( state, array ).first = state.groups.count ( ) - 1;
				java::node_at ( state, array ).count = 0;

			}

		}

		const java::node& fresh = java::node_at ( state, array );

		if ( fresh.kind == java::node_kind::ARRAY_LITERAL && at >= 0 && at < state.groups [ static_cast < size_t > ( fresh.first ) ].count ( ) && !java::has_effects ( state, value ) ) {

			state.groups [ static_cast < size_t > ( fresh.first ) ] [ static_cast < size_t > ( at ) ] = value;

			return;

		}

		if ( fresh.kind == java::node_kind::ARRAY_LITERAL && at >= 0 && at < state.groups [ static_cast < size_t > ( fresh.first ) ].count ( ) ) {

			bool later = true;

			for ( int64_t k = at; k < state.groups [ static_cast < size_t > ( fresh.first ) ].count ( ); k++ ) {

				const java::node& old = java::node_at ( state, state.groups [ static_cast < size_t > ( fresh.first ) ] [ static_cast < size_t > ( k ) ] );

				later = later && ( java::is_constant ( old ) && ( old.value == 0 && old.real == 0.0 ) );

			}

			if ( later ) {

				state.groups [ static_cast < size_t > ( fresh.first ) ] [ static_cast < size_t > ( at ) ] = value;

				return;

			}

		}

	}

	if ( shared && !java::is_stable ( state, array ) && java::node_at ( state, array ).kind != java::node_kind::STORAGE ) {

		java::java_type type = java::node_at ( state, array ).type;
		int32_t temp = spill_value ( state, sim, array );

		array = read_storage ( state, temp, type );

	}

	int32_t target = java::add_node ( state, java::node_kind::ELEMENT );

	java::node_at ( state, target ).a = array;
	java::node_at ( state, target ).b = index;
	java::node_at ( state, target ).type = array_element ( state, code, array );
	add_step ( state, sim, java::step_kind::STORE, target, value );

}

int32_t decompiler::jvm::make_call ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins, java::member_info& member ) {

	int32_t count = member.param_count;
	base::list < int32_t > args;

	args.resize ( static_cast < size_t > ( count ) );

	for ( int32_t i = count - 1; i >= 0; i-- )
		args [ static_cast < size_t > ( i ) ] = pop_value ( state, sim );

	int32_t made = java::add_node ( state, java::node_kind::CALL );

	java::node_at ( state, made ).member = member;
	java::node_at ( state, made ).type = member.type;
	java::node_at ( state, made ).first = state.arguments.count ( );
	java::node_at ( state, made ).count = count;

	for ( int32_t value : args )
		state.arguments.push ( value );

	return made;

}

void decompiler::jvm::op_invoke ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins ) {

	java::member_info member;

	if ( !member_of ( state, sim.from, ins.index, member, true ) ) {

		state.failed = true;
		state.problem = L"a call refers to a broken constant pool entry";

		return;

	}

	bool init = java::text_is ( state, member.name, L"<init>" );
	int32_t made = make_call ( state, sim, ins, member );
	java::node& call = java::node_at ( state, made );

	if ( ins.code == 0xB8 ) {

		call.call = java::call_kind::STATIC;

	} else {

		int32_t receiver = pop_value ( state, sim );
		java::node& item = java::node_at ( state, made );

		item.a = receiver;
		item.call = ins.code == 0xB9 ? java::call_kind::INTERFACE : java::call_kind::VIRTUAL;

		if ( ins.code == 0xB7 ) {

			const java::node& target = java::node_at ( state, receiver );
			bool self = target.kind == java::node_kind::STORAGE && target.value == 0 && !state.is_static;

			if ( init && target.kind == java::node_kind::UNINIT ) {

				java::node built = java::node_at ( state, made );

				built.kind = java::node_kind::NEW_OBJECT;
				built.a = -1;
				built.type = target.type;
				java::node_at ( state, receiver ) = built;

				if ( !occurrences ( sim, receiver ) )
					add_step ( state, sim, java::step_kind::EXPRESSION, -1, receiver );

				return;

			}

			if ( init ) {

				java::node& fixed = java::node_at ( state, made );

				fixed.call = self && java::same_text_at ( state, member.owner, state.owner ) ? java::call_kind::CONSTRUCT_THIS : java::call_kind::CONSTRUCT_SUPER;
				fixed.type = java::kind_type ( java::type_kind::VOID );

				if ( !self ) {

					fixed.kind = java::node_kind::NEW_OBJECT;
					fixed.a = -1;

				}

				add_step ( state, sim, java::step_kind::EXPRESSION, -1, made );

				return;

			}

			if ( self && !java::same_text_at ( state, member.owner, state.owner ) )
				java::node_at ( state, made ).call = java::call_kind::SUPER;
			else
				java::node_at ( state, made ).call = java::call_kind::SPECIAL;

		}

	}

	if ( member.type.kind == java::type_kind::VOID && !member.type.dims )
		add_step ( state, sim, java::step_kind::EXPRESSION, -1, made );
	else
		push_value ( sim, made );

}

void decompiler::jvm::op_dynamic ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins ) {

	int32_t made = dynamic_call ( state, sim, ins.index );

	if ( made < 0 ) {

		if ( !state.failed ) {

			state.failed = true;
			state.problem = L"an invokedynamic site couldn't be read";

		}

		return;

	}

	const java::java_type& type = java::node_at ( state, made ).type;

	if ( type.kind == java::type_kind::VOID && !type.dims )
		add_step ( state, sim, java::step_kind::EXPRESSION, -1, made );
	else
		push_value ( sim, made );

}

void decompiler::jvm::op_dup ( java::method_state& state, jvm_sim& sim, uint8_t code ) {

	auto wide = [ & ] ( int32_t value ) {

		return java::is_wide ( java::node_at ( state, value ).type );

	};

	auto twin = [ & ] ( int32_t value ) {

		if ( java::node_at ( state, value ).kind == java::node_kind::STORAGE )
			return java::copy_node ( state, value );

		return value;

	};

	switch ( code ) {

		case 0x59: {

			int32_t a = pop_raw ( state, sim );

			push_value ( sim, a );
			push_value ( sim, twin ( a ) );

			return;

		}

		case 0x5A: {

			int32_t a = pop_raw ( state, sim );
			int32_t b = pop_raw ( state, sim );

			push_value ( sim, twin ( a ) );
			push_value ( sim, b );
			push_value ( sim, a );

			return;

		}

		case 0x5B: {

			int32_t a = pop_raw ( state, sim );
			int32_t b = pop_raw ( state, sim );

			if ( wide ( b ) ) {

				push_value ( sim, twin ( a ) );
				push_value ( sim, b );
				push_value ( sim, a );

				return;

			}

			int32_t c = pop_raw ( state, sim );

			push_value ( sim, twin ( a ) );
			push_value ( sim, c );
			push_value ( sim, b );
			push_value ( sim, a );

			return;

		}

		case 0x5C: {

			int32_t a = pop_raw ( state, sim );

			if ( wide ( a ) ) {

				push_value ( sim, a );
				push_value ( sim, twin ( a ) );

				return;

			}

			int32_t b = pop_raw ( state, sim );

			push_value ( sim, b );
			push_value ( sim, a );
			push_value ( sim, twin ( b ) );
			push_value ( sim, twin ( a ) );

			return;

		}

		case 0x5D: {

			int32_t a = pop_raw ( state, sim );

			if ( wide ( a ) ) {

				int32_t b = pop_raw ( state, sim );

				push_value ( sim, twin ( a ) );
				push_value ( sim, b );
				push_value ( sim, a );

				return;

			}

			int32_t b = pop_raw ( state, sim );
			int32_t c = pop_raw ( state, sim );

			push_value ( sim, twin ( b ) );
			push_value ( sim, twin ( a ) );
			push_value ( sim, c );
			push_value ( sim, b );
			push_value ( sim, a );

			return;

		}

		case 0x5E: {

			int32_t a = pop_raw ( state, sim );

			if ( wide ( a ) ) {

				int32_t b = pop_raw ( state, sim );

				if ( wide ( b ) ) {

					push_value ( sim, twin ( a ) );
					push_value ( sim, b );
					push_value ( sim, a );

					return;

				}

				int32_t c = pop_raw ( state, sim );

				push_value ( sim, twin ( a ) );
				push_value ( sim, c );
				push_value ( sim, b );
				push_value ( sim, a );

				return;

			}

			int32_t b = pop_raw ( state, sim );
			int32_t c = pop_raw ( state, sim );

			if ( wide ( c ) ) {

				push_value ( sim, twin ( b ) );
				push_value ( sim, twin ( a ) );
				push_value ( sim, c );
				push_value ( sim, b );
				push_value ( sim, a );

				return;

			}

			int32_t d = pop_raw ( state, sim );

			push_value ( sim, twin ( b ) );
			push_value ( sim, twin ( a ) );
			push_value ( sim, d );
			push_value ( sim, c );
			push_value ( sim, b );
			push_value ( sim, a );

			return;

		}

		case 0x5F: {

			int32_t a = pop_raw ( state, sim );
			int32_t b = pop_raw ( state, sim );

			push_value ( sim, a );
			push_value ( sim, b );

			return;

		}

		default:
			return;

	}

}

decompiler::java::op_kind decompiler::jvm::branch_op ( uint8_t code ) {

	switch ( code ) {

		case 0x99:
		case 0x9F:
		case 0xA5:
		case 0xC6:
			return java::op_kind::EQ;

		case 0x9A:
		case 0xA0:
		case 0xA6:
		case 0xC7:
			return java::op_kind::NE;

		case 0x9B:
		case 0xA1:
			return java::op_kind::LT;

		case 0x9C:
		case 0xA2:
			return java::op_kind::GE;

		case 0x9D:
		case 0xA3:
			return java::op_kind::GT;

		default:
			return java::op_kind::LE;

	}

}

int32_t decompiler::jvm::make_condition ( java::method_state& state, jvm_sim& sim, uint8_t code ) {

	java::op_kind op = branch_op ( code );
	java::java_type boolean = java::kind_type ( java::type_kind::BOOLEAN );

	if ( ( code >= 0x9F && code <= 0xA6 ) ) {

		int32_t b = pop_value ( state, sim );
		int32_t a = pop_value ( state, sim );

		return java::add_binary ( state, op, a, b, boolean );

	}

	int32_t value = pop_value ( state, sim );

	if ( code == 0xC6 || code == 0xC7 ) {

		int32_t empty = java::add_node ( state, java::node_kind::NULL_REF );

		java::node_at ( state, empty ).type = java::node_at ( state, value ).type;

		return java::add_binary ( state, op, value, empty, boolean );

	}

	const java::node& item = java::node_at ( state, value );

	if ( item.kind == java::node_kind::COMPARE )
		return java::add_binary ( state, op, item.a, item.b, boolean );

	return java::add_binary ( state, op, value, java::add_int ( state, 0, java::type_kind::INT ), boolean );

}

int32_t decompiler::jvm::cast_node ( java::method_state& state, int32_t value, java::type_kind kind, bool widening ) {

	int32_t made = java::add_node ( state, java::node_kind::CAST );

	java::node_at ( state, made ).a = value;
	java::node_at ( state, made ).type = java::kind_type ( kind );

	if ( widening )
		java::node_at ( state, made ).flags |= java::node_widening;

	return made;

}

bool decompiler::jvm::step_instruction ( java::method_state& state, jvm_sim& sim, const ::jvm::instruction& ins ) {

	uint8_t code = ins.code;

	sim.address = ins.address;

	auto binary = [ & ] ( java::op_kind op, java::type_kind kind ) {

		int32_t b = pop_value ( state, sim );
		int32_t a = pop_value ( state, sim );

		push_value ( sim, java::add_binary ( state, op, a, b, java::kind_type ( kind ) ) );

	};

	auto kind_of = [ ] ( int32_t offset ) {

		switch ( offset & 3 ) {

			case 0:
				return java::type_kind::INT;

			case 1:
				return java::type_kind::LONG;

			case 2:
				return java::type_kind::FLOAT;

			default:
				return java::type_kind::DOUBLE;

		}

	};

	auto local_type = [ & ] ( int32_t kind ) {

		if ( kind == 4 )
			return java::object_type ( state, L"java.lang.Object" );

		return load_type ( static_cast < uint8_t > ( kind ) );

	};

	if ( code == 0x00 || code == 0xCA )
		return true;

	if ( code == 0x01 ) {

		int32_t made = java::add_node ( state, java::node_kind::NULL_REF );

		java::node_at ( state, made ).type.kind = java::type_kind::NULL_TYPE;
		push_value ( sim, made );

		return true;

	}

	if ( code >= 0x02 && code <= 0x08 ) {

		push_value ( sim, java::add_int ( state, static_cast < int32_t > ( code ) - 3, java::type_kind::INT ) );

		return true;

	}

	if ( code == 0x09 || code == 0x0A ) {

		push_value ( sim, java::add_int ( state, code - 0x09, java::type_kind::LONG ) );

		return true;

	}

	if ( code >= 0x0B && code <= 0x0F ) {

		bool single = code <= 0x0D;
		int32_t made = java::add_node ( state, single ? java::node_kind::FLOAT : java::node_kind::DOUBLE );

		java::node_at ( state, made ).real = static_cast < double > ( single ? code - 0x0B : code - 0x0E );
		java::node_at ( state, made ).type = java::kind_type ( single ? java::type_kind::FLOAT : java::type_kind::DOUBLE );
		push_value ( sim, made );

		return true;

	}

	if ( code == 0x10 || code == 0x11 ) {

		push_value ( sim, java::add_int ( state, ins.value, java::type_kind::INT ) );

		return true;

	}

	if ( code >= 0x12 && code <= 0x14 ) {

		push_value ( sim, constant_node ( state, sim.from, ins.index ) );

		return true;

	}

	if ( code >= 0x15 && code <= 0x19 ) {

		push_value ( sim, read_storage ( state, static_cast < int32_t > ( ins.index ), local_type ( code - 0x15 ) ) );

		return true;

	}

	if ( code >= 0x1A && code <= 0x2D ) {

		int32_t offset = code - 0x1A;

		push_value ( sim, read_storage ( state, offset % 4, local_type ( offset / 4 ) ) );

		return true;

	}

	if ( code >= 0x2E && code <= 0x35 ) {

		int32_t index = pop_value ( state, sim );
		int32_t array = pop_value ( state, sim );
		int32_t made = java::add_node ( state, java::node_kind::ELEMENT );

		java::node_at ( state, made ).a = array;
		java::node_at ( state, made ).b = index;
		java::node_at ( state, made ).type = array_element ( state, code, array );
		push_value ( sim, made );

		return true;

	}

	if ( code >= 0x36 && code <= 0x3A ) {

		store_local ( state, sim, static_cast < int32_t > ( ins.index ), local_type ( code - 0x36 ) );

		return true;

	}

	if ( code >= 0x3B && code <= 0x4E ) {

		int32_t offset = code - 0x3B;

		store_local ( state, sim, offset % 4, local_type ( offset / 4 ) );

		return true;

	}

	if ( code >= 0x4F && code <= 0x56 ) {

		store_element ( state, sim, code );

		return true;

	}

	if ( code == 0x57 || code == 0x58 ) {

		int32_t value = pop_raw ( state, sim );
		bool shared = occurrences ( sim, value ) > 0;

		if ( code == 0x58 && !java::is_wide ( java::node_at ( state, value ).type ) ) {

			int32_t other = pop_raw ( state, sim );

			if ( !occurrences ( sim, other ) && java::has_effects ( state, other ) && java::node_at ( state, other ).kind != java::node_kind::UNINIT )
				add_step ( state, sim, java::step_kind::EXPRESSION, -1, other );

		}

		if ( !shared && java::has_effects ( state, value ) && java::node_at ( state, value ).kind != java::node_kind::UNINIT )
			add_step ( state, sim, java::step_kind::EXPRESSION, -1, value );

		return true;

	}

	if ( code >= 0x59 && code <= 0x5F ) {

		op_dup ( state, sim, code );

		return true;

	}

	if ( code >= 0x60 && code <= 0x73 ) {

		java::op_kind ops [ 5 ] = { java::op_kind::ADD, java::op_kind::SUB, java::op_kind::MUL, java::op_kind::DIV, java::op_kind::REM };

		binary ( ops [ ( code - 0x60 ) / 4 ], kind_of ( code - 0x60 ) );

		return true;

	}

	if ( code >= 0x74 && code <= 0x77 ) {

		int32_t value = pop_value ( state, sim );
		int32_t made = java::add_node ( state, java::node_kind::UNARY );

		java::node_at ( state, made ).op = java::op_kind::NEG;
		java::node_at ( state, made ).a = value;
		java::node_at ( state, made ).type = java::kind_type ( kind_of ( code - 0x74 ) );
		push_value ( sim, made );

		return true;

	}

	if ( code >= 0x78 && code <= 0x83 ) {

		java::op_kind ops [ 6 ] = { java::op_kind::SHL, java::op_kind::SHR, java::op_kind::USHR, java::op_kind::AND, java::op_kind::OR, java::op_kind::XOR };

		binary ( ops [ ( code - 0x78 ) / 2 ], ( code - 0x78 ) % 2 ? java::type_kind::LONG : java::type_kind::INT );

		return true;

	}

	if ( code == 0x84 ) {

		int32_t local = static_cast < int32_t > ( ins.index );
		java::java_type type = java::kind_type ( java::type_kind::INT );
		int32_t value = java::add_binary ( state, java::op_kind::ADD, read_storage ( state, local, type ), java::add_int ( state, ins.value, java::type_kind::INT ), type );

		add_step ( state, sim, java::step_kind::STORE, read_storage ( state, local, type ), value );

		return true;

	}

	if ( code >= 0x85 && code <= 0x93 ) {

		const java::type_kind kinds [ 15 ] = { java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::LONG, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::BYTE, java::type_kind::CHAR, java::type_kind::SHORT };
		const bool widening [ 15 ] = { true, true, true, false, true, true, false, false, true, false, false, false, false, false, false };
		int32_t value = pop_value ( state, sim );

		push_value ( sim, cast_node ( state, value, kinds [ code - 0x85 ], widening [ code - 0x85 ] ) );

		return true;

	}

	if ( code >= 0x94 && code <= 0x98 ) {

		int32_t b = pop_value ( state, sim );
		int32_t a = pop_value ( state, sim );
		int32_t made = java::add_node ( state, java::node_kind::COMPARE );

		java::node_at ( state, made ).a = a;
		java::node_at ( state, made ).b = b;
		java::node_at ( state, made ).type = java::kind_type ( java::type_kind::INT );
		push_value ( sim, made );

		return true;

	}

	if ( ( code >= 0x99 && code <= 0xA6 ) || code == 0xC6 || code == 0xC7 ) {

		java::block_at ( state, sim.block ).condition = make_condition ( state, sim, code );

		return true;

	}

	if ( code == 0xA7 || code == 0xC8 )
		return true;

	if ( code == 0xA8 || code == 0xA9 || code == 0xC9 ) {

		state.failed = true;
		state.problem = L"it uses jsr/ret subroutines";

		return false;

	}

	if ( code == 0xAA || code == 0xAB ) {

		java::block_at ( state, sim.block ).value = pop_value ( state, sim );

		return true;

	}

	if ( code >= 0xAC && code <= 0xB0 ) {

		java::block_at ( state, sim.block ).value = pop_value ( state, sim );

		return true;

	}

	if ( code == 0xB1 )
		return true;

	if ( code >= 0xB2 && code <= 0xB5 ) {

		java::member_info member;

		if ( !member_of ( state, sim.from, ins.index, member, false ) ) {

			state.failed = true;
			state.problem = L"a field refers to a broken constant pool entry";

			return false;

		}

		if ( code == 0xB2 ) {

			int32_t made = java::add_node ( state, java::node_kind::STATIC_FIELD );

			java::node_at ( state, made ).member = member;
			java::node_at ( state, made ).type = member.type;
			push_value ( sim, made );

			return true;

		}

		if ( code == 0xB3 ) {

			int32_t value = pop_value ( state, sim );
			int32_t target = java::add_node ( state, java::node_kind::STATIC_FIELD );

			java::node_at ( state, target ).member = member;
			java::node_at ( state, target ).type = member.type;
			add_step ( state, sim, java::step_kind::STORE, target, value );

			return true;

		}

		if ( code == 0xB4 ) {

			int32_t object = pop_value ( state, sim );
			int32_t made = java::add_node ( state, java::node_kind::FIELD );

			java::node_at ( state, made ).member = member;
			java::node_at ( state, made ).type = member.type;
			java::node_at ( state, made ).a = object;
			push_value ( sim, made );

			return true;

		}

		int32_t value = pop_value ( state, sim );
		int32_t object = pop_value ( state, sim );
		int32_t target = java::add_node ( state, java::node_kind::FIELD );

		java::node_at ( state, target ).member = member;
		java::node_at ( state, target ).type = member.type;
		java::node_at ( state, target ).a = object;
		add_step ( state, sim, java::step_kind::STORE, target, value );

		return true;

	}

	if ( code >= 0xB6 && code <= 0xB9 ) {

		op_invoke ( state, sim, ins );

		return !state.failed;

	}

	if ( code == 0xBA ) {

		op_dynamic ( state, sim, ins );

		return !state.failed;

	}

	if ( code == 0xBB ) {

		java::java_type type = class_type ( state, sim.from, ins.index );
		int32_t made = java::add_node ( state, java::node_kind::UNINIT );

		java::node_at ( state, made ).type = type;
		push_value ( sim, made );

		return true;

	}

	if ( code == 0xBC || code == 0xBD || code == 0xC5 ) {

		java::java_type type;
		int32_t dims = 1;

		if ( code == 0xBC ) {

			const java::type_kind kinds [ 8 ] = { java::type_kind::BOOLEAN, java::type_kind::CHAR, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::BYTE, java::type_kind::SHORT, java::type_kind::INT, java::type_kind::LONG };

			type = java::kind_type ( ins.value >= 4 && ins.value <= 11 ? kinds [ ins.value - 4 ] : java::type_kind::INT );
			type.dims = 1;

		} else if ( code == 0xBD ) {

			type = java::array_of ( class_type ( state, sim.from, ins.index ), 1 );

		} else {

			type = class_type ( state, sim.from, ins.index );
			dims = ins.value;

		}

		base::list < int32_t > sizes;

		sizes.resize ( static_cast < size_t > ( dims ) );

		for ( int32_t i = dims - 1; i >= 0; i-- )
			sizes [ static_cast < size_t > ( i ) ] = pop_value ( state, sim );

		int32_t made = java::add_node ( state, java::node_kind::NEW_ARRAY );

		java::node_at ( state, made ).type = type;
		java::node_at ( state, made ).first = state.arguments.count ( );
		java::node_at ( state, made ).count = dims;

		for ( int32_t value : sizes )
			state.arguments.push ( value );

		push_value ( sim, made );

		return true;

	}

	if ( code == 0xBE ) {

		int32_t array = pop_value ( state, sim );
		int32_t made = java::add_node ( state, java::node_kind::LENGTH );

		java::node_at ( state, made ).a = array;
		java::node_at ( state, made ).type = java::kind_type ( java::type_kind::INT );
		push_value ( sim, made );

		return true;

	}

	if ( code == 0xBF ) {

		java::block_at ( state, sim.block ).value = pop_value ( state, sim );

		return true;

	}

	if ( code == 0xC0 || code == 0xC1 ) {

		java::java_type type = class_type ( state, sim.from, ins.index );
		int32_t value = pop_value ( state, sim );
		int32_t made = java::add_node ( state, code == 0xC0 ? java::node_kind::CAST : java::node_kind::INSTANCE_OF );

		java::node_at ( state, made ).a = value;
		java::node_at ( state, made ).type = code == 0xC0 ? type : java::kind_type ( java::type_kind::BOOLEAN );

		if ( code == 0xC1 )
			java::node_at ( state, made ).member.type = type;

		push_value ( sim, made );

		return true;

	}

	if ( code == 0xC2 || code == 0xC3 ) {

		int32_t value = pop_value ( state, sim );

		add_step ( state, sim, code == 0xC2 ? java::step_kind::MONITOR_ENTER : java::step_kind::MONITOR_EXIT, -1, value );

		return true;

	}

	state.failed = true;
	state.problem = L"it holds an opcode the decompiler doesn't model";

	return false;

}

void decompiler::jvm::finish_block ( java::method_state& state, jvm_sim& sim, int32_t block, base::list < int32_t >& work ) {

	java::block& item = java::block_at ( state, block );
	base::list < int32_t > targets;

	switch ( item.exit ) {

		case java::exit_kind::FALL:
		case java::exit_kind::JUMP:
			targets.push ( item.taken );
			break;

		case java::exit_kind::BRANCH:
			targets.push ( item.taken );
			targets.push ( item.fall );
			break;

		case java::exit_kind::SWITCH:

			for ( int32_t target : item.cases )
				targets.push ( target );

			targets.push ( item.fall );

			break;

		default:
			break;

	}

	int32_t depth = sim.stack.count ( );
	base::list < java::java_type > types;

	for ( int32_t j = 0; j < depth; j++ ) {

		int32_t value = sim.stack [ static_cast < size_t > ( j ) ];
		const java::node& entry = java::node_at ( state, value );

		types.push ( entry.type );

		if ( entry.kind == java::node_kind::STORAGE && entry.value == sim.slot_base + j && ( entry.flags & java::node_spilled ) )
			continue;

		java::step made;

		made.kind = java::step_kind::STORE;
		made.target = read_storage ( state, sim.slot_base + j, entry.type );
		made.value = value;
		made.address = item.last_address;
		java::block_at ( state, block ).steps.push ( made );

	}

	for ( int32_t target : targets ) {

		if ( target < 0 || target >= state.blocks.count ( ) )
			continue;

		java::block& next = java::block_at ( state, target );

		if ( next.entry_depth < 0 ) {

			next.entry_depth = depth;
			sim.entry_types [ static_cast < size_t > ( target ) ] = types;
			work.push ( target );

			continue;

		}

		if ( next.entry_depth != depth ) {

			state.failed = true;
			state.problem = L"the operand stack depth disagrees where paths meet";

		}

	}

}

bool decompiler::jvm::simulate_block ( java::method_state& state, jvm_sim& sim, int32_t block, base::list < int32_t >& work ) {

	java::block& item = java::block_at ( state, block );

	if ( item.simulated )
		return true;

	item.simulated = true;
	sim.block = block;
	sim.stack.clear ( );

	if ( item.handler ) {

		int32_t caught = java::add_node ( state, java::node_kind::CAUGHT );

		java::node_at ( state, caught ).type = java::object_type ( state, L"java.lang.Throwable" );

		for ( const java::catch_entry& entry : state.handlers ) {

			if ( entry.block == block && !entry.any ) {

				java::node_at ( state, caught ).type = entry.type;

				break;

			}

		}

		push_value ( sim, caught );

	} else {

		const base::list < java::java_type >& types = sim.entry_types [ static_cast < size_t > ( block ) ];

		for ( int32_t j = 0; j < java::block_at ( state, block ).entry_depth && j < types.count ( ); j++ ) {

			int32_t value = read_storage ( state, sim.slot_base + j, types [ static_cast < size_t > ( j ) ] );

			java::node_at ( state, value ).flags |= java::node_spilled;
			push_value ( sim, value );

		}

	}

	int32_t first = sim.first [ static_cast < size_t > ( block ) ];
	int32_t count = sim.count [ static_cast < size_t > ( block ) ];

	for ( int32_t i = 0; i < count; i++ ) {

		if ( null_check_idiom ( sim, first + i, first + count ) ) {

			i += 2;

			continue;

		}

		const ::jvm::instruction& ins = sim.code [ static_cast < size_t > ( first + i ) ];

		if ( !step_instruction ( state, sim, ins ) )
			return false;

		if ( sim.stack.count ( ) > 4096 ) {

			state.failed = true;
			state.problem = L"the operand stack grows without bound";

			return false;

		}

	}

	finish_block ( state, sim, block, work );

	return !state.failed;

}

bool decompiler::jvm::simulate ( java::method_state& state, jvm_sim& sim ) {

	base::list < int32_t > work;

	sim.entry_types.clear ( );
	sim.entry_types.resize ( static_cast < size_t > ( state.blocks.count ( ) ) );

	if ( state.blocks.empty ( ) )
		return false;

	java::block_at ( state, 0 ).entry_depth = 0;
	work.push ( 0 );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		if ( java::block_at ( state, b ).handler ) {

			java::block_at ( state, b ).entry_depth = 1;
			work.push ( b );

		}

	}

	while ( !work.empty ( ) ) {

		int32_t block = work.back ( );

		work.pop ( );

		if ( !simulate_block ( state, sim, block, work ) )
			return false;

	}

	for ( java::block& item : state.blocks ) {

		if ( !item.simulated )
			item.absorbed = true;

	}

	return true;

}