#include "decompiler/dalvik/lift/lift.h"
#include "decompiler/java/types/types.h"
#include "dalvik/decoder/decoder.h"

int32_t decompiler::dalvik::reg_of ( const ::dalvik::instruction& ins, int32_t index ) {

	if ( index < 0 || index >= ins.count )
		return 0;

	return ins.operands [ index ].reg;

}

void decompiler::dalvik::call_registers ( const ::dalvik::instruction& ins, base::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const ::dalvik::operand& item = ins.operands [ i ];

		if ( item.type == ::dalvik::kind::LIST ) {

			for ( int32_t k = 0; k < item.count && k < 5; k++ )
				out.push ( item.regs [ k ] );

			return;

		}

		if ( item.type == ::dalvik::kind::RANGE ) {

			for ( int32_t k = 0; k < item.count; k++ )
				out.push ( item.reg + k );

			return;

		}

	}

}

int32_t decompiler::dalvik::read_reg ( java::method_state& state, int32_t reg, java::java_type type ) {

	if ( reg >= state.storage_count ) {

		state.failed = true;
		state.problem = L"an instruction names a register past the frame";

		return java::add_int ( state, 0, java::type_kind::INT );

	}

	return java::add_storage ( state, reg, type );

}

void decompiler::dalvik::emit ( java::method_state& state, dex_sim& sim, java::step_kind kind, int32_t target, int32_t value ) {

	java::step made;

	made.kind = kind;
	made.target = target;
	made.value = value;
	made.address = sim.address;
	java::block_at ( state, sim.block ).steps.push ( made );

	if ( kind == java::step_kind::STORE && target >= 0 && java::node_at ( state, target ).kind == java::node_kind::STORAGE ) {

		int32_t reg = static_cast < int32_t > ( java::node_at ( state, target ).value );

		if ( reg >= 0 && reg < sim.pending.count ( ) )
			sim.pending [ static_cast < size_t > ( reg ) ] = -1;

	}

}

void decompiler::dalvik::store_reg ( java::method_state& state, dex_sim& sim, int32_t reg, int32_t value ) {

	java::java_type type = java::node_at ( state, value ).type;
	int32_t target = read_reg ( state, reg, type );

	emit ( state, sim, java::step_kind::STORE, target, value );

}

int32_t decompiler::dalvik::raw_constant ( java::method_state& state, int64_t value, bool wide ) {

	int32_t made = java::add_node ( state, wide ? java::node_kind::LONG : java::node_kind::INT );

	java::node_at ( state, made ).value = wide ? value : static_cast < int32_t > ( value );
	java::node_at ( state, made ).flags |= java::node_raw;

	if ( wide )
		java::node_at ( state, made ).type = java::kind_type ( java::type_kind::LONG );

	return made;

}

decompiler::java::op_kind decompiler::dalvik::arithmetic ( int32_t index ) {

	const java::op_kind ops [ 11 ] = { java::op_kind::ADD, java::op_kind::SUB, java::op_kind::MUL, java::op_kind::DIV, java::op_kind::REM, java::op_kind::AND, java::op_kind::OR, java::op_kind::XOR, java::op_kind::SHL, java::op_kind::SHR, java::op_kind::USHR };

	return index >= 0 && index < 11 ? ops [ index ] : java::op_kind::ADD;

}

int32_t decompiler::dalvik::binary_value ( java::method_state& state, java::op_kind op, int32_t a, int32_t b, java::type_kind kind ) {

	return java::add_binary ( state, op, a, b, java::kind_type ( kind ) );

}

int32_t decompiler::dalvik::invoke_node ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins, int32_t& receiver_reg, bool& constructor ) {

	uint16_t op = ins.opcode;
	base::list < int32_t > regs;
	uint32_t index = 0;

	call_registers ( ins, regs );
	receiver_reg = -1;
	constructor = false;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == ::dalvik::kind::METHOD || ins.operands [ i ].type == ::dalvik::kind::CALL_SITE ) {

			index = ins.operands [ i ].index;

			break;

		}

	}

	if ( op == 0xFC || op == 0xFD ) {

		int32_t made = java::add_node ( state, java::node_kind::DYNAMIC );
		base::writer text;

		loader::dex_call_site ( *sim.from.part, index, text );

		int32_t name = java::add_text ( state, text.text ( ) );

		java::node_at ( state, made ).member.name = name;
		java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.Object" );
		java::node_at ( state, made ).first = state.arguments.count ( );
		java::node_at ( state, made ).count = regs.count ( );

		base::list < int32_t > args;

		for ( int32_t reg : regs )
			args.push ( read_reg ( state, reg, java::java_type ( ) ) );

		for ( int32_t value : args )
			state.arguments.push ( value );

		return made;

	}

	java::member_info member;

	if ( !method_of ( state, sim.from, index, member ) ) {

		state.failed = true;
		state.problem = L"a call names a method the dex doesn't define";

		return java::add_int ( state, 0, java::type_kind::INT );

	}

	bool is_static = op == 0x71 || op == 0x77;
	int32_t position = 0;
	int32_t receiver = -1;
	java::java_type owner;

	owner.kind = java::type_kind::OBJECT;
	owner.name = member.owner;

	if ( !is_static && !regs.empty ( ) ) {

		receiver_reg = regs [ 0 ];
		receiver = read_reg ( state, regs [ 0 ], owner );
		position = 1;

	}

	base::list < int32_t > args;

	for ( int32_t p = 0; p < member.param_count && position < regs.count ( ); p++ ) {

		java::java_type type = state.param_types [ static_cast < size_t > ( member.first_param + p ) ];

		args.push ( read_reg ( state, regs [ static_cast < size_t > ( position ) ], type ) );
		position += java::is_wide ( type ) ? 2 : 1;

	}

	for ( ; position < regs.count ( ) && ( op == 0xFA || op == 0xFB ); position++ )
		args.push ( read_reg ( state, regs [ static_cast < size_t > ( position ) ], java::java_type ( ) ) );

	int32_t made = java::add_node ( state, java::node_kind::CALL );
	java::node& item = java::node_at ( state, made );

	item.member = member;
	item.type = member.type;
	item.a = receiver;
	item.first = state.arguments.count ( );
	item.count = args.count ( );

	switch ( op ) {

		case 0x6F:
		case 0x75:
			item.call = java::call_kind::SUPER;
			break;

		case 0x70:
		case 0x76:
			item.call = java::call_kind::SPECIAL;
			break;

		case 0x71:
		case 0x77:
			item.call = java::call_kind::STATIC;
			break;

		case 0x72:
		case 0x78:
			item.call = java::call_kind::INTERFACE;
			break;

		default:
			item.call = java::call_kind::VIRTUAL;
			break;

	}

	for ( int32_t value : args )
		state.arguments.push ( value );

	constructor = java::text_is ( state, member.name, L"<init>" );

	return made;

}

int32_t decompiler::dalvik::lift_invoke ( java::method_state& state, dex_sim& sim, int32_t index ) {

	const ::dalvik::instruction& ins = sim.code [ static_cast < size_t > ( index ) ];
	int32_t receiver = -1;
	bool constructor = false;
	int32_t made = invoke_node ( state, sim, ins, receiver, constructor );

	if ( state.failed )
		return 1;

	int32_t last = sim.first [ static_cast < size_t > ( sim.block ) ] + sim.count [ static_cast < size_t > ( sim.block ) ];
	bool result = index + 1 < last && sim.code [ static_cast < size_t > ( index + 1 ) ].opcode >= 0x0A && sim.code [ static_cast < size_t > ( index + 1 ) ].opcode <= 0x0C && sim.code [ static_cast < size_t > ( index + 1 ) ].part == ::dalvik::piece::NONE;

	if ( constructor && receiver >= 0 ) {

		java::node& item = java::node_at ( state, made );
		int32_t pending = receiver < sim.pending.count ( ) ? sim.pending [ static_cast < size_t > ( receiver ) ] : -1;

		if ( pending >= 0 ) {

			java::block& owner = java::block_at ( state, sim.block );
			java::java_type type = java::node_at ( state, owner.steps [ static_cast < size_t > ( pending ) ].value ).type;

			owner.steps.remove_at ( static_cast < size_t > ( pending ) );

			for ( int32_t& value : sim.pending ) {

				if ( value > pending )
					value--;

			}

			item.kind = java::node_kind::NEW_OBJECT;
			item.a = -1;
			item.type = type;
			store_reg ( state, sim, receiver, made );

			return 1;

		}

		bool self = receiver == state.self_storage && state.is_ctor;

		if ( self ) {

			item.call = java::same_text_at ( state, item.member.owner, state.owner ) ? java::call_kind::CONSTRUCT_THIS : java::call_kind::CONSTRUCT_SUPER;
			item.type = java::kind_type ( java::type_kind::VOID );
			emit ( state, sim, java::step_kind::EXPRESSION, -1, made );

			return 1;

		}

		java::java_type type;

		type.kind = java::type_kind::OBJECT;
		type.name = item.member.owner;
		item.kind = java::node_kind::NEW_OBJECT;
		item.a = -1;
		item.type = type;
		store_reg ( state, sim, receiver, made );

		return 1;

	}

	if ( result ) {

		const ::dalvik::instruction& next = sim.code [ static_cast < size_t > ( index + 1 ) ];

		sim.address = next.address;
		store_reg ( state, sim, reg_of ( next, 0 ), made );

		return 2;

	}

	emit ( state, sim, java::step_kind::EXPRESSION, -1, made );

	return 1;

}

int32_t decompiler::dalvik::array_payload ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins ) {

	uint64_t payload = ins.payload ( );
	const loader::binary& file = *sim.from.file;

	if ( !payload || payload + 8 > file.size )
		return -1;

	const uint8_t* bytes = file.data + payload;
	uint32_t width = static_cast < uint32_t > ( bytes [ 2 ] | ( bytes [ 3 ] << 8 ) );
	uint32_t total = static_cast < uint32_t > ( ::dalvik::read_int ( bytes, 4 ) );

	if ( ( bytes [ 0 ] | ( bytes [ 1 ] << 8 ) ) != 0x0300 || !width || width > 8 || total > 65536 || payload + 8 + static_cast < uint64_t > ( width ) * total > file.size )
		return -1;

	base::list < int32_t > parts;

	for ( uint32_t i = 0; i < total; i++ ) {

		uint64_t raw = 0;

		for ( uint32_t b = 0; b < width; b++ )
			raw |= static_cast < uint64_t > ( bytes [ 8 + i * width + b ] ) << ( b * 8 );

		int32_t shift = 64 - static_cast < int32_t > ( width ) * 8;
		int64_t value = shift ? static_cast < int64_t > ( raw << shift ) >> shift : static_cast < int64_t > ( raw );

		if ( width == 2 )
			value = static_cast < int64_t > ( static_cast < int16_t > ( raw ) );

		parts.push ( raw_constant ( state, width == 8 ? value : static_cast < int64_t > ( static_cast < int32_t > ( value ) ), width == 8 ) );

	}

	int32_t reg = reg_of ( ins, 0 );
	java::block& owner = java::block_at ( state, sim.block );

	for ( int32_t s = owner.steps.count ( ) - 1; s >= 0; s-- ) {

		const java::step& entry = owner.steps [ static_cast < size_t > ( s ) ];

		if ( entry.kind != java::step_kind::STORE || java::node_at ( state, entry.target ).kind != java::node_kind::STORAGE || java::node_at ( state, entry.target ).value != reg )
			continue;

		java::node& array = java::node_at ( state, entry.value );

		if ( array.kind != java::node_kind::NEW_ARRAY || array.count != 1 )
			break;

		int32_t size = state.arguments [ static_cast < size_t > ( array.first ) ];
		int64_t length = -1;

		if ( java::node_at ( state, size ).kind == java::node_kind::INT )
			length = java::node_at ( state, size ).value;
		else if ( java::node_at ( state, size ).kind == java::node_kind::STORAGE ) {

			int64_t size_reg = java::node_at ( state, size ).value;

			for ( int32_t k = s - 1; k >= 0; k-- ) {

				const java::step& def = owner.steps [ static_cast < size_t > ( k ) ];

				if ( def.kind == java::step_kind::STORE && java::node_at ( state, def.target ).kind == java::node_kind::STORAGE && java::node_at ( state, def.target ).value == size_reg ) {

					if ( java::node_at ( state, def.value ).kind == java::node_kind::INT )
						length = java::node_at ( state, def.value ).value;

					break;

				}

			}

		}

		if ( length != static_cast < int64_t > ( total ) )
			break;

		state.groups.push ( parts );
		array.kind = java::node_kind::ARRAY_LITERAL;
		array.first = state.groups.count ( ) - 1;
		array.count = 0;

		return 0;

	}

	for ( uint32_t i = 0; i < total; i++ ) {

		int32_t target = java::add_node ( state, java::node_kind::ELEMENT );
		int32_t array = read_reg ( state, reg, java::java_type ( ) );
		int32_t position = java::add_int ( state, i, java::type_kind::INT );

		java::node_at ( state, target ).a = array;
		java::node_at ( state, target ).b = position;
		emit ( state, sim, java::step_kind::STORE, target, parts [ i ] );

	}

	return 0;

}

bool decompiler::dalvik::switch_payload ( java::method_state& state, dex_sim& sim, const ::dalvik::instruction& ins, java::block& item ) {

	uint64_t payload = ins.payload ( );
	const loader::binary& file = *sim.from.file;

	if ( !payload || payload + 4 > file.size )
		return false;

	const uint8_t* bytes = file.data + payload;
	uint32_t ident = static_cast < uint32_t > ( bytes [ 0 ] | ( bytes [ 1 ] << 8 ) );
	uint32_t total = static_cast < uint32_t > ( bytes [ 2 ] | ( bytes [ 3 ] << 8 ) );

	auto block_for = [ & ] ( int64_t units ) {

		int64_t target = static_cast < int64_t > ( ins.address ) + units * 2 - static_cast < int64_t > ( sim.code_address );

		if ( target < 0 || target / 2 >= sim.units )
			return -1;

		return sim.block_of [ static_cast < size_t > ( target / 2 ) ];

	};

	if ( ident == 0x0100 && ins.opcode == 0x2B && payload + 8 + total * 4ull <= file.size ) {

		int32_t first = ::dalvik::read_int ( bytes, 4 );

		for ( uint32_t k = 0; k < total; k++ ) {

			item.keys.push ( static_cast < int64_t > ( first ) + k );
			item.cases.push ( block_for ( ::dalvik::read_int ( bytes, 8 + k * 4ull ) ) );

		}

		return true;

	}

	if ( ident == 0x0200 && ins.opcode == 0x2C && payload + 4 + total * 8ull <= file.size ) {

		for ( uint32_t k = 0; k < total; k++ ) {

			item.keys.push ( ::dalvik::read_int ( bytes, 4 + k * 4ull ) );
			item.cases.push ( block_for ( ::dalvik::read_int ( bytes, 4 + total * 4ull + k * 4ull ) ) );

		}

		return true;

	}

	return false;

}

int32_t decompiler::dalvik::lift_instruction ( java::method_state& state, dex_sim& sim, int32_t index ) {

	const ::dalvik::instruction& ins = sim.code [ static_cast < size_t > ( index ) ];
	uint16_t op = ins.opcode;
	java::block& item = java::block_at ( state, sim.block );
	java::java_type unknown;
	java::java_type integer = java::kind_type ( java::type_kind::INT );
	java::java_type object = java::object_type ( state, L"java.lang.Object" );
	const loader::dex_part& part = *sim.from.part;

	sim.address = ins.address;

	auto index_of = [ & ] ( ) {

		for ( int32_t i = 0; i < ins.count; i++ ) {

			::dalvik::kind type = ins.operands [ i ].type;

			if ( type == ::dalvik::kind::STRING || type == ::dalvik::kind::TYPE || type == ::dalvik::kind::FIELD || type == ::dalvik::kind::METHOD || type == ::dalvik::kind::PROTO || type == ::dalvik::kind::METHOD_HANDLE || type == ::dalvik::kind::CALL_SITE )
				return ins.operands [ i ].index;

		}

		return 0u;

	};

	auto literal = [ & ] ( ) {

		for ( int32_t i = 0; i < ins.count; i++ ) {

			::dalvik::kind type = ins.operands [ i ].type;

			if ( type == ::dalvik::kind::LITERAL || type == ::dalvik::kind::WIDE )
				return ins.operands [ i ].value;

		}

		return static_cast < int64_t > ( 0 );

	};

	auto kind_for = [ ] ( int32_t family ) {

		switch ( family ) {

			case 1:
				return java::type_kind::LONG;

			case 2:
				return java::type_kind::FLOAT;

			case 3:
				return java::type_kind::DOUBLE;

			default:
				return java::type_kind::INT;

		}

	};

	if ( ins.part != ::dalvik::piece::NONE || op == 0x00 )
		return 1;

	if ( op >= 0x01 && op <= 0x09 ) {

		store_reg ( state, sim, reg_of ( ins, 0 ), read_reg ( state, reg_of ( ins, 1 ), op >= 0x07 ? object : unknown ) );

		return 1;

	}

	if ( op >= 0x0A && op <= 0x0C ) {

		state.failed = true;
		state.problem = L"a move-result has no call before it";

		return 1;

	}

	if ( op == 0x0D ) {

		int32_t caught = java::add_node ( state, java::node_kind::CAUGHT );

		java::node_at ( state, caught ).type = java::object_type ( state, L"java.lang.Throwable" );

		for ( const java::catch_entry& entry : state.handlers ) {

			if ( entry.block == sim.block && !entry.any ) {

				java::node_at ( state, caught ).type = entry.type;

				break;

			}

		}

		store_reg ( state, sim, reg_of ( ins, 0 ), caught );

		return 1;

	}

	if ( op == 0x0E )
		return 1;

	if ( op >= 0x0F && op <= 0x11 ) {

		item.value = read_reg ( state, reg_of ( ins, 0 ), state.result );

		return 1;

	}

	if ( op >= 0x12 && op <= 0x19 ) {

		store_reg ( state, sim, reg_of ( ins, 0 ), raw_constant ( state, literal ( ), op >= 0x16 ) );

		return 1;

	}

	if ( op == 0x1A || op == 0x1B ) {

		int32_t made = java::add_node ( state, java::node_kind::STRING );
		int32_t text = string_of ( state, part, index_of ( ) );

		java::node_at ( state, made ).text = text;
		java::node_at ( state, made ).type = java::object_type ( state, L"java.lang.String" );
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x1C ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		int32_t made = java::add_node ( state, java::node_kind::CLASS_LITERAL );

		java::node_at ( state, made ).type = type;
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x1D || op == 0x1E ) {

		emit ( state, sim, op == 0x1D ? java::step_kind::MONITOR_ENTER : java::step_kind::MONITOR_EXIT, -1, read_reg ( state, reg_of ( ins, 0 ), object ) );

		return 1;

	}

	if ( op == 0x1F ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		int32_t value = read_reg ( state, reg_of ( ins, 0 ), object );
		int32_t made = java::add_node ( state, java::node_kind::CAST );

		java::node_at ( state, made ).a = value;
		java::node_at ( state, made ).type = type;
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x20 ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		int32_t value = read_reg ( state, reg_of ( ins, 1 ), object );
		int32_t made = java::add_node ( state, java::node_kind::INSTANCE_OF );

		java::node_at ( state, made ).a = value;
		java::node_at ( state, made ).member.type = type;
		java::node_at ( state, made ).type = java::kind_type ( java::type_kind::BOOLEAN );
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x21 ) {

		int32_t value = read_reg ( state, reg_of ( ins, 1 ), unknown );
		int32_t made = java::add_node ( state, java::node_kind::LENGTH );

		java::node_at ( state, made ).a = value;
		java::node_at ( state, made ).type = integer;
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x22 ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		int32_t made = java::add_node ( state, java::node_kind::UNINIT );
		int32_t reg = reg_of ( ins, 0 );

		java::node_at ( state, made ).type = type;
		store_reg ( state, sim, reg, made );

		if ( reg < sim.pending.count ( ) )
			sim.pending [ static_cast < size_t > ( reg ) ] = java::block_at ( state, sim.block ).steps.count ( ) - 1;

		return 1;

	}

	if ( op == 0x23 ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		int32_t size = read_reg ( state, reg_of ( ins, 1 ), integer );
		int32_t made = java::add_node ( state, java::node_kind::NEW_ARRAY );

		java::node_at ( state, made ).type = type;
		java::node_at ( state, made ).first = state.arguments.count ( );
		java::node_at ( state, made ).count = 1;
		state.arguments.push ( size );
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op == 0x24 || op == 0x25 ) {

		java::java_type type = type_of ( state, part, index_of ( ) );
		java::java_type inner = java::element_type ( type );
		base::list < int32_t > regs;
		base::list < int32_t > parts;

		call_registers ( ins, regs );

		for ( int32_t reg : regs )
			parts.push ( read_reg ( state, reg, inner ) );

		state.groups.push ( parts );

		int32_t made = java::add_node ( state, java::node_kind::ARRAY_LITERAL );

		java::node_at ( state, made ).type = type;
		java::node_at ( state, made ).first = state.groups.count ( ) - 1;

		int32_t last = sim.first [ static_cast < size_t > ( sim.block ) ] + sim.count [ static_cast < size_t > ( sim.block ) ];

		if ( index + 1 < last && sim.code [ static_cast < size_t > ( index + 1 ) ].opcode == 0x0C ) {

			sim.address = sim.code [ static_cast < size_t > ( index + 1 ) ].address;
			store_reg ( state, sim, reg_of ( sim.code [ static_cast < size_t > ( index + 1 ) ], 0 ), made );

			return 2;

		}

		return 1;

	}

	if ( op == 0x26 ) {

		if ( array_payload ( state, sim, ins ) < 0 ) {

			state.failed = true;
			state.problem = L"a fill-array-data payload is broken";

		}

		return 1;

	}

	if ( op == 0x27 ) {

		item.value = read_reg ( state, reg_of ( ins, 0 ), java::object_type ( state, L"java.lang.Throwable" ) );

		return 1;

	}

	if ( op >= 0x28 && op <= 0x2A )
		return 1;

	if ( op == 0x2B || op == 0x2C ) {

		java::block& owner = java::block_at ( state, sim.block );

		owner.value = read_reg ( state, reg_of ( ins, 0 ), integer );

		if ( !switch_payload ( state, sim, ins, owner ) ) {

			state.failed = true;
			state.problem = L"a switch payload is broken";

		}

		return 1;

	}

	if ( op >= 0x2D && op <= 0x31 ) {

		java::type_kind kind = op <= 0x2E ? java::type_kind::FLOAT : ( op <= 0x30 ? java::type_kind::DOUBLE : java::type_kind::LONG );
		int32_t left = read_reg ( state, reg_of ( ins, 1 ), java::kind_type ( kind ) );
		int32_t right = read_reg ( state, reg_of ( ins, 2 ), java::kind_type ( kind ) );
		int32_t made = java::add_node ( state, java::node_kind::COMPARE );

		java::node_at ( state, made ).a = left;
		java::node_at ( state, made ).b = right;
		java::node_at ( state, made ).type = integer;
		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op >= 0x32 && op <= 0x3D ) {

		const java::op_kind ops [ 6 ] = { java::op_kind::EQ, java::op_kind::NE, java::op_kind::LT, java::op_kind::GE, java::op_kind::GT, java::op_kind::LE };
		int32_t left = read_reg ( state, reg_of ( ins, 0 ), unknown );
		int32_t right = op <= 0x37 ? read_reg ( state, reg_of ( ins, 1 ), unknown ) : raw_constant ( state, 0, false );

		java::block_at ( state, sim.block ).condition = java::add_binary ( state, ops [ ( op - 0x32 ) % 6 ], left, right, java::kind_type ( java::type_kind::BOOLEAN ) );

		return 1;

	}

	if ( op >= 0x44 && op <= 0x51 ) {

		bool put = op >= 0x4B;
		int32_t kind = ( op - 0x44 ) % 7;
		java::java_type types [ 7 ] = { unknown, unknown, object, java::kind_type ( java::type_kind::BOOLEAN ), java::kind_type ( java::type_kind::BYTE ), java::kind_type ( java::type_kind::CHAR ), java::kind_type ( java::type_kind::SHORT ) };
		int32_t array = read_reg ( state, reg_of ( ins, 1 ), unknown );
		int32_t position = read_reg ( state, reg_of ( ins, 2 ), integer );
		int32_t element = java::add_node ( state, java::node_kind::ELEMENT );

		java::node_at ( state, element ).a = array;
		java::node_at ( state, element ).b = position;
		java::node_at ( state, element ).type = types [ kind ];

		if ( put )
			emit ( state, sim, java::step_kind::STORE, element, read_reg ( state, reg_of ( ins, 0 ), types [ kind ] ) );
		else
			store_reg ( state, sim, reg_of ( ins, 0 ), element );

		return 1;

	}

	if ( op >= 0x52 && op <= 0x6D ) {

		java::member_info member;

		if ( !field_of ( state, sim.from, index_of ( ), member ) ) {

			state.failed = true;
			state.problem = L"a field reference is out of range";

			return 1;

		}

		bool instance = op <= 0x5F;
		bool put = ( op >= 0x59 && op <= 0x5F ) || op >= 0x67;
		int32_t node = java::add_node ( state, instance ? java::node_kind::FIELD : java::node_kind::STATIC_FIELD );
		java::java_type owner;

		owner.kind = java::type_kind::OBJECT;
		owner.name = member.owner;

		if ( instance ) {

			int32_t object_value = read_reg ( state, reg_of ( ins, 1 ), owner );

			java::node_at ( state, node ).a = object_value;

		}

		java::node_at ( state, node ).member = member;
		java::node_at ( state, node ).type = member.type;

		if ( put )
			emit ( state, sim, java::step_kind::STORE, node, read_reg ( state, reg_of ( ins, 0 ), member.type ) );
		else
			store_reg ( state, sim, reg_of ( ins, 0 ), node );

		return 1;

	}

	if ( ( op >= 0x6E && op <= 0x72 ) || ( op >= 0x74 && op <= 0x78 ) || op >= 0xFA ) {

		if ( op == 0xFE || op == 0xFF ) {

			base::writer text;

			if ( op == 0xFE )
				loader::dex_handle ( part, index_of ( ), text );
			else
				loader::dex_proto ( part, index_of ( ), text );

			int32_t made = java::add_node ( state, op == 0xFE ? java::node_kind::METHOD_HANDLE : java::node_kind::METHOD_TYPE );
			int32_t offset = java::add_text ( state, text.text ( ) );

			java::node_at ( state, made ).text = offset;
			java::node_at ( state, made ).type = java::object_type ( state, op == 0xFE ? L"java.lang.invoke.MethodHandle" : L"java.lang.invoke.MethodType" );
			store_reg ( state, sim, reg_of ( ins, 0 ), made );

			return 1;

		}

		return lift_invoke ( state, sim, index );

	}

	if ( op >= 0x7B && op <= 0x8F ) {

		int32_t source = read_reg ( state, reg_of ( ins, 1 ), unknown );
		int32_t made = -1;

		if ( op <= 0x80 ) {

			const java::type_kind kinds [ 6 ] = { java::type_kind::INT, java::type_kind::INT, java::type_kind::LONG, java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::DOUBLE };

			made = java::add_node ( state, java::node_kind::UNARY );
			java::node_at ( state, made ).op = ( op == 0x7C || op == 0x7E ) ? java::op_kind::NOT : java::op_kind::NEG;
			java::node_at ( state, made ).a = source;
			java::node_at ( state, made ).type = java::kind_type ( kinds [ op - 0x7B ] );
			java::node_at ( state, source ).type = java::kind_type ( kinds [ op - 0x7B ] );

		} else {

			const java::type_kind from [ 15 ] = { java::type_kind::INT, java::type_kind::INT, java::type_kind::INT, java::type_kind::LONG, java::type_kind::LONG, java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::FLOAT, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::DOUBLE, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::INT, java::type_kind::INT };
			const java::type_kind to [ 15 ] = { java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::FLOAT, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::LONG, java::type_kind::DOUBLE, java::type_kind::INT, java::type_kind::LONG, java::type_kind::FLOAT, java::type_kind::BYTE, java::type_kind::CHAR, java::type_kind::SHORT };
			const bool widening [ 15 ] = { true, true, true, false, true, true, false, false, true, false, false, false, false, false, false };
			int32_t at = op - 0x81;

			java::node_at ( state, source ).type = java::kind_type ( from [ at ] );
			made = java::add_node ( state, java::node_kind::CAST );
			java::node_at ( state, made ).a = source;
			java::node_at ( state, made ).type = java::kind_type ( to [ at ] );

			if ( widening [ at ] )
				java::node_at ( state, made ).flags |= java::node_widening;

		}

		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	if ( op >= 0x90 && op <= 0xCF ) {

		bool two = op >= 0xB0;
		int32_t at = op - ( two ? 0xB0 : 0x90 );
		int32_t family = at < 11 ? 0 : ( at < 22 ? 1 : ( at < 27 ? 2 : 3 ) );
		int32_t within = at < 11 ? at : ( at < 22 ? at - 11 : ( at < 27 ? at - 22 : at - 27 ) );
		java::type_kind kind = kind_for ( family );
		java::java_type shift = java::kind_type ( java::type_kind::INT );
		bool shifting = within >= 8;
		int32_t left = read_reg ( state, reg_of ( ins, two ? 0 : 1 ), java::kind_type ( kind ) );
		int32_t right = read_reg ( state, reg_of ( ins, two ? 1 : 2 ), shifting ? shift : java::kind_type ( kind ) );

		store_reg ( state, sim, reg_of ( ins, 0 ), binary_value ( state, arithmetic ( within ), left, right, kind ) );

		return 1;

	}

	if ( op >= 0xD0 && op <= 0xE2 ) {

		bool small = op >= 0xD8;
		int32_t within = op - ( small ? 0xD8 : 0xD0 );
		int32_t source = read_reg ( state, reg_of ( ins, 1 ), integer );
		int32_t constant = java::add_int ( state, literal ( ), java::type_kind::INT );
		int32_t made = within == 1 ? binary_value ( state, java::op_kind::SUB, constant, source, java::type_kind::INT ) : binary_value ( state, arithmetic ( within ), source, constant, java::type_kind::INT );

		store_reg ( state, sim, reg_of ( ins, 0 ), made );

		return 1;

	}

	state.failed = true;
	state.problem = L"it holds an opcode the decompiler doesn't model";

	return 1;

}
