#include "python/jit/compiler/compiler.h"

int32_t python::jit_condition_for ( op mark ) {

	switch ( mark ) {

		case op::LESS:
			return CC_LESS;

		case op::LESS_EQUAL:
			return CC_LESS_EQUAL;

		case op::GREATER:
			return CC_GREATER;

		case op::GREATER_EQUAL:
			return CC_GREATER_EQUAL;

		case op::EQUAL:
			return CC_EQUAL;

		case op::NOT_EQUAL:
			return CC_NOT_EQUAL;

		default:
			return -1;

	}

}

python::jit_compiler::jit_compiler ( interpreter& target, int32_t index ) : owner ( target ), function ( index ) {

	offsets = compiled_access::offsets ( target );

}

const python::node& python::jit_compiler::at ( int32_t index ) const {

	return owner.code.nodes [ static_cast < size_t > ( index ) ];

}

bool python::jit_compiler::local ( const node& item ) const {

	return item.type == node_kind::NAME && item.bound == binding::LOCAL && item.hops == 0 && item.slot >= 0;

}

bool python::jit_compiler::simple ( int32_t index ) const {

	const node& item = at ( index );

	return item.type == node_kind::CONSTANT || local ( item );

}

void python::jit_compiler::note_temp ( int32_t index ) {

	if ( index + 1 > temps )
		temps = index + 1;

}

const python::value& python::jit_compiler::constant ( jit_operand item ) const {

	return owner.code.constants [ static_cast < size_t > ( item.index ) ];

}

int32_t python::jit_compiler::base_of ( jit_operand item, int32_t scratch, int32_t& displacement ) {

	if ( item.kind == operand_kind::SLOT ) {

		displacement = item.index * static_cast < int32_t > ( sizeof ( value ) );

		return R12;

	}

	if ( item.kind == operand_kind::TEMP ) {

		displacement = item.index * static_cast < int32_t > ( sizeof ( value ) );

		return R13;

	}

	displacement = 0;
	out.move_immediate ( scratch, reinterpret_cast < uint64_t > ( &constant ( item ) ) );

	return scratch;

}

void python::jit_compiler::pointer ( jit_operand item, int32_t reg ) {

	if ( item.kind == operand_kind::CONSTANT ) {

		out.move_immediate ( reg, reinterpret_cast < uint64_t > ( &constant ( item ) ) );

		return;

	}

	out.address ( reg, item.kind == operand_kind::SLOT ? R12 : R13, item.index * static_cast < int32_t > ( sizeof ( value ) ) );

}

void python::jit_compiler::set_line ( ) {

	out.store_dword ( R14, offsets.line, static_cast < uint32_t > ( line ) );

}

void python::jit_compiler::call_helper ( const void* target ) {

	out.call_absolute ( target );

}

void python::jit_compiler::check_status ( ) {

	out.compare_dword ( RAX, 0 );
	out.branch ( CC_EQUAL, raise_label );
	set_line ( );

}

void python::jit_compiler::step_check ( int32_t statement_line ) {

	line = statement_line;
	set_line ( );
	out.increment_memory ( R14, offsets.steps );
	out.load ( RAX, R14, offsets.steps );
	out.compare_memory ( RAX, R14, offsets.limit );
	out.branch ( CC_GREATER, overrun_label );

}

void python::jit_compiler::safepoint ( ) {

	int32_t skip = out.label ( );

	out.load ( RAX, R14, offsets.allocated );
	out.compare_memory ( RAX, R14, offsets.threshold );
	out.branch ( CC_LESS, skip );
	out.move ( RCX, RBX );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::collect ) );
	set_line ( );
	out.bind ( skip );

}

void python::jit_compiler::guard_int ( jit_operand item, int32_t slow ) {

	if ( item.kind == operand_kind::CONSTANT ) {

		if ( constant ( item ).tag != kind::INT )
			out.jump ( slow );

		return;

	}

	int32_t displacement = 0;
	int32_t base_reg = base_of ( item, R10, displacement );

	out.compare_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::INT ) );
	out.branch ( CC_NOT_EQUAL, slow );

}

void python::jit_compiler::load_number ( jit_operand item, int32_t reg ) {

	if ( item.kind == operand_kind::CONSTANT ) {

		out.move_immediate ( reg, static_cast < uint64_t > ( constant ( item ).number ) );

		return;

	}

	int32_t displacement = 0;
	int32_t base_reg = base_of ( item, R10, displacement );

	out.load ( reg, base_reg, displacement + offsets.value_number );

}

void python::jit_compiler::write_int ( int32_t temp, int32_t slow ) {

	int32_t displacement = temp * static_cast < int32_t > ( sizeof ( value ) );

	out.compare_byte ( R13, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::OBJECT ) );
	out.branch ( CC_EQUAL, slow );
	out.store_byte ( R13, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::INT ) );
	out.store ( R13, displacement + offsets.value_number, RAX );

}

void python::jit_compiler::copy_into ( int32_t base_reg, int32_t displacement, jit_operand item, bool slot_target ) {

	int32_t slow = out.label ( );
	int32_t done = out.label ( );

	if ( item.kind == operand_kind::CONSTANT && constant ( item ).tag == kind::OBJECT )
		out.jump ( slow );
	else {

		out.compare_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::OBJECT ) );
		out.branch ( CC_EQUAL, slow );

		if ( item.kind == operand_kind::CONSTANT ) {

			const value& known = constant ( item );

			out.store_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( known.tag ) );
			out.move_immediate ( RAX, known.bits );
			out.store ( base_reg, displacement + offsets.value_number, RAX );

		} else {

			int32_t source_displacement = 0;
			int32_t source = base_of ( item, R10, source_displacement );

			out.compare_byte ( source, source_displacement + offsets.value_tag, static_cast < uint8_t > ( kind::OBJECT ) );
			out.branch ( CC_EQUAL, slow );
			out.load ( RAX, source, source_displacement );
			out.store ( base_reg, displacement, RAX );
			out.load ( RAX, source, source_displacement + 8 );
			out.store ( base_reg, displacement + 8, RAX );

		}

		out.jump ( done );

	}

	out.bind ( slow );
	out.move ( RCX, RBX );
	out.address ( RDX, base_reg, displacement );
	pointer ( item, R8 );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::copy ) );
	set_line ( );
	out.bind ( done );

}

void python::jit_compiler::copy_to_temp ( int32_t temp, jit_operand item ) {

	note_temp ( temp );

	if ( item.kind == operand_kind::TEMP && item.index == temp )
		return;

	copy_into ( R13, temp * static_cast < int32_t > ( sizeof ( value ) ), item, false );

}

void python::jit_compiler::store_local ( int32_t slot, jit_operand item ) {

	if ( item.kind == operand_kind::SLOT && item.index == slot )
		return;

	copy_into ( R12, slot * static_cast < int32_t > ( sizeof ( value ) ), item, true );

}

python::jit_operand python::jit_compiler::generic ( int32_t index, int32_t temp ) {

	jit_operand made;

	note_temp ( temp );
	made.kind = operand_kind::TEMP;
	made.index = temp;
	out.move ( RCX, RBX );
	out.move_immediate ( RDX, static_cast < uint64_t > ( index ) );
	out.address ( R8, R13, temp * static_cast < int32_t > ( sizeof ( value ) ) );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::evaluate ) );
	check_status ( );

	return made;

}

python::jit_operand python::jit_compiler::arithmetic ( op mark, int32_t temp, bool in_place, jit_operand left, jit_operand right ) {

	jit_operand made;
	int32_t slow = out.label ( );
	int32_t done = out.label ( );
	bool fast = mark == op::PLUS || mark == op::MINUS || mark == op::STAR || mark == op::AMPERSAND || mark == op::PIPE || mark == op::CARET || mark == op::DOUBLE_SLASH || mark == op::PERCENT;

	note_temp ( temp );
	made.kind = operand_kind::TEMP;
	made.index = temp;

	if ( fast ) {

		guard_int ( left, slow );
		guard_int ( right, slow );
		load_number ( left, RAX );
		load_number ( right, RCX );

		switch ( mark ) {

			case op::PLUS:
				out.alu ( ALU_ADD, RAX, RCX );
				out.branch ( CC_OVERFLOW, slow );
				break;

			case op::MINUS:
				out.alu ( ALU_SUB, RAX, RCX );
				out.branch ( CC_OVERFLOW, slow );
				break;

			case op::STAR:
				out.multiply ( RAX, RCX );
				out.branch ( CC_OVERFLOW, slow );
				break;

			case op::AMPERSAND:
				out.alu ( ALU_AND, RAX, RCX );
				break;

			case op::PIPE:
				out.alu ( ALU_OR, RAX, RCX );
				break;

			case op::CARET:
				out.alu ( ALU_XOR, RAX, RCX );
				break;

			default: {

				int32_t fixed = out.label ( );

				out.alu ( ALU_TEST, RCX, RCX );
				out.branch ( CC_EQUAL, slow );
				out.move_immediate ( R8, ~0ull );
				out.alu ( ALU_CMP, RCX, R8 );
				out.branch ( CC_EQUAL, slow );
				out.sign_extend ( );
				out.divide ( RCX );
				out.alu ( ALU_TEST, RDX, RDX );
				out.branch ( CC_EQUAL, fixed );
				out.move ( R8, RDX );
				out.alu ( ALU_XOR, R8, RCX );
				out.branch ( CC_NOT_SIGN, fixed );
				out.decrement ( RAX );
				out.alu ( ALU_ADD, RDX, RCX );
				out.bind ( fixed );

				if ( mark == op::PERCENT )
					out.move ( RAX, RDX );

				break;

			}

		}

		write_int ( temp, slow );
		out.jump ( done );

	}

	out.bind ( slow );
	out.move ( RCX, RBX );
	out.move_immediate ( RDX, static_cast < uint64_t > ( static_cast < uint32_t > ( static_cast < int32_t > ( mark ) | ( temp << 8 ) ) ) );
	pointer ( left, R8 );
	pointer ( right, R9 );
	call_helper ( in_place ? reinterpret_cast < const void* > ( &compiled_access::inplace ) : reinterpret_cast < const void* > ( &compiled_access::binary ) );
	check_status ( );
	out.bind ( done );

	return made;

}

python::jit_operand python::jit_compiler::negate ( int32_t index, int32_t temp ) {

	const node item = at ( index );
	jit_operand operand = expression ( item.a, temp );
	jit_operand made;
	int32_t slow = out.label ( );
	int32_t done = out.label ( );

	note_temp ( temp );
	made.kind = operand_kind::TEMP;
	made.index = temp;
	guard_int ( operand, slow );
	load_number ( operand, RAX );
	out.negate ( RAX );
	out.branch ( CC_OVERFLOW, slow );
	write_int ( temp, slow );
	out.jump ( done );
	out.bind ( slow );
	out.move ( RCX, RBX );
	out.move_immediate ( RDX, static_cast < uint64_t > ( static_cast < uint32_t > ( static_cast < int32_t > ( op::MINUS ) | ( temp << 8 ) ) ) );
	pointer ( operand, R8 );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::unary ) );
	check_status ( );
	out.bind ( done );

	return made;

}

python::jit_operand python::jit_compiler::call ( int32_t index, int32_t temp ) {

	const node item = at ( index );

	if ( item.count > 1000 )
		return generic ( index, temp );

	for ( int32_t i = 0; i < item.count; i++ ) {

		node_kind type = at ( owner.code.items [ static_cast < size_t > ( item.first + i ) ] ).type;

		if ( type == node_kind::STAR || type == node_kind::KEYWORD || type == node_kind::DOUBLE_STAR )
			return generic ( index, temp );

	}

	const node callee = at ( item.a );
	bool method = callee.type == node_kind::ATTRIBUTE;
	jit_operand head = expression ( method ? callee.a : item.a, temp );

	copy_to_temp ( temp, head );

	for ( int32_t i = 0; i < item.count; i++ ) {

		jit_operand argument = expression ( owner.code.items [ static_cast < size_t > ( item.first + i ) ], temp + 1 + i );

		copy_to_temp ( temp + 1 + i, argument );

	}

	out.move ( RCX, RBX );

	if ( method ) {

		out.move_immediate ( RDX, static_cast < uint64_t > ( index ) );
		out.move_immediate ( R8, static_cast < uint64_t > ( temp ) );
		out.move_immediate ( R9, static_cast < uint64_t > ( temp ) );
		call_helper ( reinterpret_cast < const void* > ( &compiled_access::call_method ) );

	} else {

		out.move_immediate ( RDX, static_cast < uint64_t > ( static_cast < uint32_t > ( temp | ( item.count << 16 ) ) ) );
		out.move_immediate ( R8, static_cast < uint64_t > ( temp ) );
		call_helper ( reinterpret_cast < const void* > ( &compiled_access::call ) );

	}

	check_status ( );

	jit_operand made;

	made.kind = operand_kind::TEMP;
	made.index = temp;

	return made;

}

python::jit_operand python::jit_compiler::expression ( int32_t index, int32_t temp ) {

	const node item = at ( index );
	jit_operand made;

	switch ( item.type ) {

		case node_kind::CONSTANT:
			made.kind = operand_kind::CONSTANT;
			made.index = static_cast < int32_t > ( item.number );
			return made;

		case node_kind::NAME: {

			if ( !local ( item ) )
				return generic ( index, temp );

			int32_t bound = out.label ( );

			out.compare_byte ( R12, item.slot * static_cast < int32_t > ( sizeof ( value ) ) + offsets.value_tag, static_cast < uint8_t > ( kind::EMPTY ) );
			out.branch ( CC_NOT_EQUAL, bound );
			out.move ( RCX, RBX );
			out.move_immediate ( RDX, static_cast < uint64_t > ( index ) );
			call_helper ( reinterpret_cast < const void* > ( &compiled_access::unbound ) );
			out.jump ( raise_label );
			out.bind ( bound );
			made.kind = operand_kind::SLOT;
			made.index = item.slot;

			return made;

		}

		case node_kind::BINARY: {

			jit_operand left = expression ( item.a, temp );

			if ( left.kind == operand_kind::SLOT && !simple ( item.b ) ) {

				copy_to_temp ( temp, left );
				left.kind = operand_kind::TEMP;
				left.index = temp;

			}

			jit_operand right = expression ( item.b, temp + 1 );

			return arithmetic ( item.mark, temp, false, left, right );

		}

		case node_kind::UNARY:

			if ( item.mark == op::MINUS )
				return negate ( index, temp );

			return generic ( index, temp );

		case node_kind::CALL:
			return call ( index, temp );

		case node_kind::IF_EXP: {

			int32_t otherwise = out.label ( );
			int32_t done = out.label ( );

			branch ( item.a, otherwise, false, temp );
			copy_to_temp ( temp, expression ( item.b, temp ) );
			out.jump ( done );
			out.bind ( otherwise );
			copy_to_temp ( temp, expression ( item.c, temp ) );
			out.bind ( done );
			made.kind = operand_kind::TEMP;
			made.index = temp;

			return made;

		}

		default:
			return generic ( index, temp );

	}

}

void python::jit_compiler::truth ( jit_operand item, int32_t target, bool when ) {

	if ( item.kind == operand_kind::CONSTANT ) {

		const value& known = constant ( item );

		if ( known.tag == kind::NONE || known.tag == kind::BOOL || known.tag == kind::INT ) {

			bool holds = known.tag != kind::NONE && known.number != 0;

			if ( holds == when )
				out.jump ( target );

			return;

		}

	}

	int32_t number = out.label ( );
	int32_t falsy = out.label ( );
	int32_t done = out.label ( );
	int32_t displacement = 0;
	int32_t base_reg = base_of ( item, R11, displacement );

	out.compare_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::INT ) );
	out.branch ( CC_EQUAL, number );
	out.compare_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::BOOL ) );
	out.branch ( CC_EQUAL, number );
	out.compare_byte ( base_reg, displacement + offsets.value_tag, static_cast < uint8_t > ( kind::NONE ) );
	out.branch ( CC_EQUAL, falsy );
	out.move ( RCX, RBX );
	pointer ( item, RDX );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::truthy ) );
	out.compare_dword ( RAX, 0 );
	out.branch ( CC_LESS, raise_label );
	set_line ( );
	out.branch ( when ? CC_NOT_EQUAL : CC_EQUAL, target );
	out.jump ( done );
	out.bind ( number );

	if ( item.kind == operand_kind::CONSTANT )
		base_reg = base_of ( item, R11, displacement );

	out.load ( RAX, base_reg, displacement + offsets.value_number );
	out.alu ( ALU_TEST, RAX, RAX );
	out.branch ( when ? CC_NOT_EQUAL : CC_EQUAL, target );
	out.jump ( done );
	out.bind ( falsy );

	if ( !when )
		out.jump ( target );

	out.bind ( done );

}

void python::jit_compiler::branch ( int32_t index, int32_t target, bool when, int32_t temp ) {

	const node item = at ( index );

	if ( item.type == node_kind::NOT ) {

		branch ( item.a, target, !when, temp );

		return;

	}

	if ( item.type == node_kind::AND || item.type == node_kind::OR ) {

		bool both = item.type == node_kind::AND;

		if ( when != both ) {

			branch ( item.a, target, when, temp );
			branch ( item.b, target, when, temp );

			return;

		}

		int32_t skip = out.label ( );

		branch ( item.a, skip, !when, temp );
		branch ( item.b, target, when, temp );
		out.bind ( skip );

		return;

	}

	if ( item.type == node_kind::COMPARE && item.count == 2 && jit_condition_for ( static_cast < op > ( item.number & 0xFF ) ) >= 0 ) {

		op mark = static_cast < op > ( item.number & 0xFF );
		int32_t first = owner.code.items [ static_cast < size_t > ( item.first ) ];
		int32_t second = owner.code.items [ static_cast < size_t > ( item.first + 1 ) ];
		jit_operand left = expression ( first, temp );

		if ( left.kind == operand_kind::SLOT && !simple ( second ) ) {

			copy_to_temp ( temp, left );
			left.kind = operand_kind::TEMP;
			left.index = temp;

		}

		jit_operand right = expression ( second, temp + 1 );
		int32_t slow = out.label ( );
		int32_t done = out.label ( );
		int32_t condition = jit_condition_for ( mark );

		guard_int ( left, slow );
		guard_int ( right, slow );
		load_number ( left, RAX );
		load_number ( right, RCX );
		out.alu ( ALU_CMP, RAX, RCX );
		out.branch ( when ? condition : ( condition ^ 1 ), target );
		out.jump ( done );
		out.bind ( slow );
		out.move ( RCX, RBX );
		out.move_immediate ( RDX, static_cast < uint64_t > ( static_cast < int32_t > ( mark ) ) );
		pointer ( left, R8 );
		pointer ( right, R9 );
		call_helper ( reinterpret_cast < const void* > ( &compiled_access::compare ) );
		out.compare_dword ( RAX, 0 );
		out.branch ( CC_LESS, raise_label );
		set_line ( );
		out.branch ( when ? CC_NOT_EQUAL : CC_EQUAL, target );
		out.bind ( done );

		return;

	}

	truth ( expression ( index, temp ), target, when );

}

void python::jit_compiler::delegate ( int32_t index ) {

	int32_t next = out.label ( );

	out.move ( RCX, RBX );
	out.move_immediate ( RDX, static_cast < uint64_t > ( index ) );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::execute ) );
	out.compare_dword ( RAX, static_cast < int32_t > ( flow::NEXT ) );
	out.branch ( CC_EQUAL, next );
	out.compare_dword ( RAX, static_cast < int32_t > ( flow::RETURN ) );
	out.branch ( CC_EQUAL, return_label );
	out.compare_dword ( RAX, static_cast < int32_t > ( flow::RAISE ) );
	out.branch ( CC_EQUAL, raise_label );

	if ( !loops.empty ( ) ) {

		out.compare_dword ( RAX, static_cast < int32_t > ( flow::BREAK ) );
		out.branch ( CC_EQUAL, loops.back ( ).exit );
		out.compare_dword ( RAX, static_cast < int32_t > ( flow::CONTINUE ) );
		out.branch ( CC_EQUAL, loops.back ( ).again );

	}

	out.bind ( next );

}

void python::jit_compiler::assign ( const node& item ) {

	jit_operand source = expression ( item.a, floor );

	for ( int32_t i = 0; i < item.count; i++ ) {

		int32_t target = owner.code.items [ static_cast < size_t > ( item.first + i ) ];
		const node target_node = at ( target );

		if ( local ( target_node ) ) {

			store_local ( target_node.slot, source );

			continue;

		}

		copy_to_temp ( floor, source );
		source.kind = operand_kind::TEMP;
		source.index = floor;
		out.move ( RCX, RBX );
		out.move_immediate ( RDX, static_cast < uint64_t > ( target ) );
		out.address ( R8, R13, floor * static_cast < int32_t > ( sizeof ( value ) ) );
		call_helper ( reinterpret_cast < const void* > ( &compiled_access::store ) );
		check_status ( );

	}

}

void python::jit_compiler::augmented ( int32_t index ) {

	const node item = at ( index );
	const node target = at ( item.a );

	if ( !local ( target ) ) {

		delegate ( index );

		return;

	}

	step_check ( item.line );

	jit_operand left = expression ( item.a, floor );

	if ( !simple ( item.b ) ) {

		copy_to_temp ( floor, left );
		left.kind = operand_kind::TEMP;
		left.index = floor;

	}

	jit_operand right = expression ( item.b, floor + 1 );
	jit_operand result = arithmetic ( item.mark, floor, true, left, right );

	store_local ( target.slot, result );

}

void python::jit_compiler::if_statement ( const node& item ) {

	int32_t otherwise = out.label ( );
	int32_t end = out.label ( );

	branch ( item.a, otherwise, false, floor );
	block ( item.b );

	if ( item.c >= 0 ) {

		out.jump ( end );
		out.bind ( otherwise );

		if ( at ( item.c ).type == node_kind::IF )
			statement ( item.c );
		else
			block ( item.c );

		out.bind ( end );

		return;

	}

	out.bind ( otherwise );
	out.bind ( end );

}

void python::jit_compiler::while_statement ( const node& item ) {

	jit_loop loop;
	int32_t otherwise = out.label ( );

	loop.again = out.label ( );
	loop.exit = out.label ( );
	out.bind ( loop.again );
	safepoint ( );
	branch ( item.a, otherwise, false, floor );
	loops.push ( loop );
	block ( item.b );
	loops.pop ( );
	out.jump ( loop.again );
	out.bind ( otherwise );

	if ( item.c >= 0 )
		block ( item.c );

	out.bind ( loop.exit );

}

void python::jit_compiler::for_statement ( const node& item ) {

	int32_t holder = floor;
	int32_t element = floor + 1;
	int32_t size = static_cast < int32_t > ( sizeof ( value ) );
	jit_loop loop;
	int32_t generic_step = out.label ( );
	int32_t body = out.label ( );
	int32_t otherwise = out.label ( );

	floor += 2;
	note_temp ( element );

	jit_operand source = expression ( item.b, holder );

	copy_to_temp ( holder, source );
	out.move ( RCX, RBX );
	out.address ( RDX, R13, holder * size );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::iterate ) );
	check_status ( );

	loop.again = out.label ( );
	loop.exit = out.label ( );
	out.bind ( loop.again );
	safepoint ( );

	const node target = at ( item.a );

	if ( local ( target ) ) {

		int32_t negative = out.label ( );
		int32_t have = out.label ( );
		int32_t kept = out.label ( );
		int32_t slot = target.slot * size;

		out.compare_byte ( R13, holder * size + offsets.value_tag, static_cast < uint8_t > ( kind::OBJECT ) );
		out.branch ( CC_NOT_EQUAL, generic_step );
		out.load ( RAX, R13, holder * size + offsets.value_number );
		out.compare_byte ( RAX, offsets.object_type, static_cast < uint8_t > ( shape::ITERATOR ) );
		out.branch ( CC_NOT_EQUAL, generic_step );
		out.compare_byte ( RAX, offsets.walk_mode, static_cast < uint8_t > ( walk::RANGE ) );
		out.branch ( CC_NOT_EQUAL, generic_step );
		out.compare_byte ( R12, slot + offsets.value_tag, static_cast < uint8_t > ( kind::OBJECT ) );
		out.branch ( CC_EQUAL, generic_step );
		out.load ( RCX, RAX, offsets.walk_index );
		out.load ( RDX, RAX, offsets.walk_stop );
		out.load ( R8, RAX, offsets.walk_step );
		out.alu ( ALU_TEST, R8, R8 );
		out.branch ( CC_SIGN, negative );
		out.alu ( ALU_CMP, RCX, RDX );
		out.branch ( CC_GREATER_EQUAL, otherwise );
		out.jump ( have );
		out.bind ( negative );
		out.alu ( ALU_CMP, RCX, RDX );
		out.branch ( CC_LESS_EQUAL, otherwise );
		out.bind ( have );
		out.store_byte ( R12, slot + offsets.value_tag, static_cast < uint8_t > ( kind::INT ) );
		out.store ( R12, slot + offsets.value_number, RCX );
		out.alu ( ALU_ADD, RCX, R8 );
		out.branch ( CC_NO_OVERFLOW, kept );
		out.move ( RCX, RDX );
		out.bind ( kept );
		out.store ( RAX, offsets.walk_index, RCX );
		out.jump ( body );

	}

	out.bind ( generic_step );
	out.move ( RCX, RBX );
	out.address ( RDX, R13, holder * size );
	out.address ( R8, R13, element * size );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::step ) );
	out.compare_dword ( RAX, 0 );
	out.branch ( CC_EQUAL, otherwise );
	out.branch ( CC_LESS, raise_label );
	set_line ( );

	jit_operand fetched;

	fetched.kind = operand_kind::TEMP;
	fetched.index = element;

	if ( local ( target ) )
		store_local ( target.slot, fetched );
	else {

		out.move ( RCX, RBX );
		out.move_immediate ( RDX, static_cast < uint64_t > ( item.a ) );
		out.address ( R8, R13, element * size );
		call_helper ( reinterpret_cast < const void* > ( &compiled_access::store ) );
		check_status ( );

	}

	out.bind ( body );
	loops.push ( loop );
	block ( item.c );
	loops.pop ( );
	out.jump ( loop.again );
	out.bind ( otherwise );

	if ( item.d >= 0 )
		block ( item.d );

	out.bind ( loop.exit );
	floor -= 2;

}

void python::jit_compiler::return_statement ( const node& item ) {

	if ( item.a >= 0 ) {

		jit_operand result = expression ( item.a, floor );

		out.move ( RCX, RBX );
		pointer ( result, RDX );

	} else {

		out.move ( RCX, RBX );
		out.move_immediate ( RDX, 0 );

	}

	call_helper ( reinterpret_cast < const void* > ( &compiled_access::set_return ) );
	out.jump ( return_label );

}

void python::jit_compiler::block ( int32_t index ) {

	const node item = at ( index );

	for ( int32_t i = 0; i < item.count; i++ )
		statement ( owner.code.items [ static_cast < size_t > ( item.first + i ) ] );

}

void python::jit_compiler::statement ( int32_t index ) {

	const node item = at ( index );

	switch ( item.type ) {

		case node_kind::PASS:
			step_check ( item.line );
			return;

		case node_kind::EXPR_STMT:
			step_check ( item.line );
			expression ( item.a, floor );
			return;

		case node_kind::ASSIGN:
			step_check ( item.line );
			assign ( item );
			return;

		case node_kind::AUG_ASSIGN:
			augmented ( index );
			return;

		case node_kind::IF:
			step_check ( item.line );
			if_statement ( item );
			return;

		case node_kind::WHILE:
			step_check ( item.line );
			while_statement ( item );
			return;

		case node_kind::FOR:
			step_check ( item.line );
			for_statement ( item );
			return;

		case node_kind::BREAK:
		case node_kind::CONTINUE:

			if ( loops.empty ( ) ) {

				delegate ( index );

				return;

			}

			step_check ( item.line );
			out.jump ( item.type == node_kind::BREAK ? loops.back ( ).exit : loops.back ( ).again );

			return;

		case node_kind::RETURN:
			step_check ( item.line );
			return_statement ( item );
			return;

		case node_kind::BLOCK:
			block ( index );
			return;

		default:
			delegate ( index );
			return;

	}

}

bool python::jit_compiler::build ( ) {

	const function_def& def = owner.code.functions [ static_cast < size_t > ( function ) ];

	if ( def.generator || def.body < 0 )
		return false;

	return_label = out.label ( );
	raise_label = out.label ( );
	overrun_label = out.label ( );

	int32_t exit = out.label ( );

	out.push ( RBX );
	out.push ( R12 );
	out.push ( R13 );
	out.push ( R14 );
	out.push ( R15 );
	out.add_immediate ( RSP, -32 );
	out.move ( RBX, RCX );
	out.load ( R12, RBX, offsets.context_slots );
	out.load ( R13, RBX, offsets.context_temps );
	out.load ( R14, RBX, offsets.context_owner );
	line = def.line;
	block ( def.body );
	out.move_immediate ( RAX, jit_status_next );
	out.jump ( exit );
	out.bind ( return_label );
	out.move_immediate ( RAX, jit_status_return );
	out.jump ( exit );
	out.bind ( overrun_label );
	out.move ( RCX, RBX );
	call_helper ( reinterpret_cast < const void* > ( &compiled_access::overrun ) );
	out.bind ( raise_label );
	out.move_immediate ( RAX, jit_status_raise );
	out.bind ( exit );
	out.add_immediate ( RSP, 32 );
	out.pop ( R15 );
	out.pop ( R14 );
	out.pop ( R13 );
	out.pop ( R12 );
	out.pop ( RBX );
	out.ret ( );

	if ( temps > 0xFFFF )
		return false;

	return !failed && out.finish ( );

}

bool python::jit_backend::compile ( interpreter& owner, int32_t function ) {

	if ( function < 0 || function >= owner.code.functions.count ( ) )
		return false;

	if ( tried.count ( ) < owner.code.functions.count ( ) )
		tried.resize ( owner.code.functions.size ( ) );

	if ( tried [ static_cast < size_t > ( function ) ] )
		return false;

	tried [ static_cast < size_t > ( function ) ] = 1;

	function_def& def = owner.code.functions [ static_cast < size_t > ( function ) ];

	if ( def.generator || def.compiled )
		return false;

	jit_compiler builder ( owner, function );

	if ( !builder.build ( ) )
		return false;

	void* entry = arena.place ( builder.out.code.data ( ), builder.out.code.count ( ) );

	if ( !entry )
		return false;

	jit_function* record = new jit_function ( );

	record->entry = entry;
	record->temps = builder.temps;
	record->size = builder.out.code.count ( );
	made.push ( record );
	def.compiled_state = record;
	def.compiled = &compiled_access::enter;

	return true;

}

void python::jit_backend::release ( interpreter& owner ) {

	for ( function_def& def : owner.code.functions ) {

		if ( def.compiled == &compiled_access::enter ) {

			def.compiled = nullptr;
			def.compiled_state = nullptr;

		}

	}

	for ( jit_function* item : made )
		delete item;

	made.clear ( );
	tried.clear ( );
	arena.release ( );

}

python::compiler_hook* python::create_jit_backend ( ) {

#if defined ( __x86_64__ ) || defined ( _M_X64 )
	return new jit_backend ( );
#else
	return nullptr;
#endif

}

void python::destroy_jit_backend ( compiler_hook* hook ) {

	delete static_cast < jit_backend* > ( hook );

}
