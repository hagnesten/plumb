#include "idc/jit/compiler/compiler.h"
#include "idc/engine/engine.h"
#include "platform/memory/memory.h"

idc::jit_function_compiler::jit_function_compiler ( engine& target ) : owner ( target ) {

	const char* base_address = reinterpret_cast < const char* > ( &target );

	off_steps = static_cast < int32_t > ( reinterpret_cast < const char* > ( &target.steps ) - base_address );
	off_limit = static_cast < int32_t > ( reinterpret_cast < const char* > ( &target.step_limit ) - base_address );

}

const idc::node& idc::jit_function_compiler::at ( int32_t index ) const {

	return owner.nodes [ static_cast < size_t > ( index ) ];

}

int32_t idc::jit_function_compiler::slot_type ( int32_t slot ) const {

	return slot * jit_value_size + jit_type_offset;

}

int32_t idc::jit_function_compiler::slot_number ( int32_t slot ) const {

	return slot * jit_value_size + jit_number_offset;

}

void idc::jit_function_compiler::reload ( ) {

	static const uint8_t engine_to_rcx [ 3 ] = { 0x4C, 0x89, 0xE1 };

	out.bytes ( engine_to_rcx, 3 );
	out.call ( reinterpret_cast < const void* > ( &jit_bridge::slots ) );
	out.move ( REG_R13, REG_RAX );

}

void idc::jit_function_compiler::call_with ( const void* target, int32_t first, int32_t second, bool two ) {

	static const uint8_t engine_to_rcx [ 3 ] = { 0x4C, 0x89, 0xE1 };

	out.bytes ( engine_to_rcx, 3 );
	out.byte ( 0xBA );
	out.dword ( static_cast < uint32_t > ( first ) );

	if ( two ) {

		out.byte ( 0x41 );
		out.byte ( 0xB8 );
		out.dword ( static_cast < uint32_t > ( second ) );

	}

	out.call ( target );
	out.move ( REG_R15, REG_RAX );
	reload ( );

}

void idc::jit_function_compiler::helper_execute ( int32_t index ) {

	static const uint8_t test_r15 [ 3 ] = { 0x45, 0x85, 0xFF };
	static const uint8_t compare_one [ 4 ] = { 0x41, 0x83, 0xFF, 0x01 };
	static const uint8_t compare_two [ 4 ] = { 0x41, 0x83, 0xFF, 0x02 };
	static const uint8_t flow_to_eax [ 3 ] = { 0x44, 0x89, 0xF8 };
	int32_t next = out.mark ( );

	call_with ( reinterpret_cast < const void* > ( &jit_bridge::execute ), index, 0, false );
	out.bytes ( test_r15, 3 );
	out.jump ( CC_EQUAL, next );

	if ( !loops.empty ( ) ) {

		out.bytes ( compare_one, 4 );
		out.jump ( CC_EQUAL, loops.back ( ).exit );
		out.bytes ( compare_two, 4 );
		out.jump ( CC_EQUAL, loops.back ( ).again );

	}

	out.bytes ( flow_to_eax, 3 );
	out.jump ( CC_ALWAYS, done_mark );
	out.bind ( next );

}

void idc::jit_function_compiler::helper_evaluate ( int32_t index ) {

	static const uint8_t test_r15 [ 3 ] = { 0x45, 0x85, 0xFF };

	call_with ( reinterpret_cast < const void* > ( &jit_bridge::evaluate ), index, 0, false );
	out.bytes ( test_r15, 3 );
	out.jump ( CC_NOT_EQUAL, raise_mark );

}

void idc::jit_function_compiler::tick ( int32_t loop ) {

	static const uint8_t increment [ 4 ] = { 0x49, 0xFF, 0x84, 0x24 };
	static const uint8_t decrement [ 4 ] = { 0x49, 0xFF, 0x8C, 0x24 };
	static const uint8_t load [ 4 ] = { 0x49, 0x8B, 0x84, 0x24 };
	static const uint8_t compare [ 4 ] = { 0x49, 0x3B, 0x84, 0x24 };
	static const uint8_t test_r15 [ 3 ] = { 0x45, 0x85, 0xFF };
	int32_t fine = out.mark ( );

	out.bytes ( increment, 4 );
	out.dword ( static_cast < uint32_t > ( off_steps ) );
	out.bytes ( load, 4 );
	out.dword ( static_cast < uint32_t > ( off_steps ) );
	out.bytes ( compare, 4 );
	out.dword ( static_cast < uint32_t > ( off_limit ) );
	out.jump ( CC_LESS_EQUAL, fine );
	out.bytes ( decrement, 4 );
	out.dword ( static_cast < uint32_t > ( off_steps ) );
	call_with ( reinterpret_cast < const void* > ( &jit_bridge::tick ), loop, 0, false );
	out.bytes ( test_r15, 3 );
	out.jump ( CC_EQUAL, raise_mark );
	out.bind ( fine );

}

bool idc::jit_function_compiler::arithmetic ( symbol mark ) const {

	switch ( mark ) {

		case symbol::PLUS:
		case symbol::MINUS:
		case symbol::STAR:
		case symbol::AMP:
		case symbol::PIPE:
		case symbol::CARET:
		case symbol::SHIFT_LEFT:
		case symbol::SHIFT_RIGHT:
			return true;

		default:
			return false;

	}

}

bool idc::jit_function_compiler::native ( int32_t index ) const {

	if ( index < 0 )
		return false;

	const node& item = at ( index );

	switch ( item.type ) {

		case node_kind::NUMBER:
		case node_kind::LOCAL:
			return true;

		case node_kind::UNARY:
			return ( item.op == symbol::MINUS || item.op == symbol::TILDE || item.op == symbol::BANG || item.op == symbol::PLUS ) && native ( item.a );

		case node_kind::BINARY:

			switch ( item.op ) {

				case symbol::LESS:
				case symbol::LESS_EQUAL:
				case symbol::GREATER:
				case symbol::GREATER_EQUAL:
				case symbol::EQUAL:
				case symbol::NOT_EQUAL:
				case symbol::AND_AND:
				case symbol::OR_OR:
					return native ( item.a ) && native ( item.b );

				default:
					return arithmetic ( item.op ) && native ( item.a ) && native ( item.b );

			}

		default:
			return false;

	}

}

void idc::jit_function_compiler::operate ( symbol mark ) {

	static const uint8_t add [ 3 ] = { 0x48, 0x01, 0xC8 };
	static const uint8_t subtract [ 3 ] = { 0x48, 0x29, 0xC8 };
	static const uint8_t multiply [ 4 ] = { 0x48, 0x0F, 0xAF, 0xC1 };
	static const uint8_t and_op [ 3 ] = { 0x48, 0x21, 0xC8 };
	static const uint8_t or_op [ 3 ] = { 0x48, 0x09, 0xC8 };
	static const uint8_t xor_op [ 3 ] = { 0x48, 0x31, 0xC8 };
	static const uint8_t shift_left [ 3 ] = { 0x48, 0xD3, 0xE0 };
	static const uint8_t shift_right [ 3 ] = { 0x48, 0xD3, 0xF8 };
	static const uint8_t compare [ 3 ] = { 0x48, 0x39, 0xC8 };

	switch ( mark ) {

		case symbol::PLUS: out.bytes ( add, 3 ); return;
		case symbol::MINUS: out.bytes ( subtract, 3 ); return;
		case symbol::STAR: out.bytes ( multiply, 4 ); return;
		case symbol::AMP: out.bytes ( and_op, 3 ); return;
		case symbol::PIPE: out.bytes ( or_op, 3 ); return;
		case symbol::CARET: out.bytes ( xor_op, 3 ); return;
		case symbol::SHIFT_LEFT: out.bytes ( shift_left, 3 ); return;
		case symbol::SHIFT_RIGHT: out.bytes ( shift_right, 3 ); return;
		default: break;

	}

	out.bytes ( compare, 3 );

	switch ( mark ) {

		case symbol::LESS: out.set_condition ( CC_LESS ); return;
		case symbol::LESS_EQUAL: out.set_condition ( CC_LESS_EQUAL ); return;
		case symbol::GREATER: out.set_condition ( CC_GREATER ); return;
		case symbol::GREATER_EQUAL: out.set_condition ( CC_GREATER_EQUAL ); return;
		case symbol::EQUAL: out.set_condition ( CC_EQUAL ); return;
		default: out.set_condition ( CC_NOT_EQUAL ); return;

	}

}

void idc::jit_function_compiler::expression ( int32_t index, int32_t bail ) {

	static const uint8_t negate [ 3 ] = { 0x48, 0xF7, 0xD8 };
	static const uint8_t invert [ 3 ] = { 0x48, 0xF7, 0xD0 };
	static const uint8_t test_rax [ 3 ] = { 0x48, 0x85, 0xC0 };
	static const uint8_t move_rcx [ 3 ] = { 0x48, 0x89, 0xC1 };
	const node& item = at ( index );

	switch ( item.type ) {

		case node_kind::NUMBER:
			out.move_immediate ( REG_RAX, static_cast < uint64_t > ( item.number ) );
			return;

		case node_kind::LOCAL:
			out.compare_byte ( REG_R13, slot_type ( static_cast < int32_t > ( item.number ) ), static_cast < uint8_t > ( kind::LONG ) );
			out.jump ( CC_NOT_EQUAL, bail );
			out.load ( REG_RAX, REG_R13, slot_number ( static_cast < int32_t > ( item.number ) ) );
			return;

		case node_kind::UNARY:

			expression ( item.a, bail );

			if ( item.op == symbol::MINUS )
				out.bytes ( negate, 3 );
			else if ( item.op == symbol::TILDE )
				out.bytes ( invert, 3 );
			else if ( item.op == symbol::BANG ) {

				out.bytes ( test_rax, 3 );
				out.set_condition ( CC_EQUAL );

			}

			return;

		default:
			break;

	}

	if ( item.op == symbol::AND_AND || item.op == symbol::OR_OR ) {

		int32_t decided = out.mark ( );
		int32_t finish = out.mark ( );

		expression ( item.a, bail );
		out.bytes ( test_rax, 3 );
		out.jump ( item.op == symbol::AND_AND ? CC_EQUAL : CC_NOT_EQUAL, decided );
		expression ( item.b, bail );
		out.bytes ( test_rax, 3 );
		out.set_condition ( CC_NOT_EQUAL );
		out.jump ( CC_ALWAYS, finish );
		out.bind ( decided );
		out.move_immediate ( REG_RAX, item.op == symbol::AND_AND ? 0 : 1 );
		out.bind ( finish );

		return;

	}

	expression ( item.a, bail );
	out.push ( REG_RAX );
	expression ( item.b, bail );
	out.bytes ( move_rcx, 3 );
	out.pop ( REG_RAX );
	operate ( item.op );

}

bool idc::jit_function_compiler::assignable ( int32_t index ) const {

	if ( index < 0 )
		return false;

	const node& item = at ( index );

	if ( ( item.type == node_kind::PREFIX || item.type == node_kind::POSTFIX ) && ( item.op == symbol::PLUS_PLUS || item.op == symbol::MINUS_MINUS ) )
		return item.a >= 0 && at ( item.a ).type == node_kind::LOCAL;

	if ( item.type != node_kind::ASSIGNMENT || item.a < 0 || at ( item.a ).type != node_kind::LOCAL )
		return false;

	if ( item.op == symbol::ASSIGN )
		return native ( item.b );

	return arithmetic ( compound_base ( item.op ) ) && native ( item.b );

}

void idc::jit_function_compiler::assign ( int32_t index, int32_t bail ) {

	static const uint8_t move_rcx [ 3 ] = { 0x48, 0x89, 0xC1 };
	static const uint8_t add_one [ 4 ] = { 0x48, 0x83, 0xC0, 0x01 };
	static const uint8_t subtract_one [ 4 ] = { 0x48, 0x83, 0xE8, 0x01 };
	const node& item = at ( index );
	int32_t slot = static_cast < int32_t > ( at ( item.a ).number );

	if ( item.type == node_kind::PREFIX || item.type == node_kind::POSTFIX ) {

		out.compare_byte ( REG_R13, slot_type ( slot ), static_cast < uint8_t > ( kind::LONG ) );
		out.jump ( CC_NOT_EQUAL, bail );
		out.load ( REG_RAX, REG_R13, slot_number ( slot ) );
		out.bytes ( item.op == symbol::PLUS_PLUS ? add_one : subtract_one, 4 );
		out.store ( REG_RAX, REG_R13, slot_number ( slot ) );

		return;

	}

	if ( item.op == symbol::ASSIGN ) {

		expression ( item.b, bail );
		out.compare_byte ( REG_R13, slot_type ( slot ), static_cast < uint8_t > ( kind::LONG ) );
		out.jump ( CC_NOT_EQUAL, bail );
		out.store ( REG_RAX, REG_R13, slot_number ( slot ) );

		return;

	}

	out.compare_byte ( REG_R13, slot_type ( slot ), static_cast < uint8_t > ( kind::LONG ) );
	out.jump ( CC_NOT_EQUAL, bail );
	out.load ( REG_RAX, REG_R13, slot_number ( slot ) );
	out.push ( REG_RAX );
	expression ( item.b, bail );
	out.bytes ( move_rcx, 3 );
	out.pop ( REG_RAX );
	operate ( compound_base ( item.op ) );
	out.store ( REG_RAX, REG_R13, slot_number ( slot ) );

}

void idc::jit_function_compiler::expression_statement ( int32_t index ) {

	if ( !assignable ( index ) ) {

		helper_evaluate ( index );

		return;

	}

	int32_t bail = out.mark ( );
	int32_t done = out.mark ( );

	out.move ( REG_R14, REG_RSP );
	assign ( index, bail );
	out.jump ( CC_ALWAYS, done );
	out.bind ( bail );
	out.move ( REG_RSP, REG_R14 );
	helper_evaluate ( index );
	out.bind ( done );

}

void idc::jit_function_compiler::condition ( int32_t test, int32_t report, int32_t false_mark ) {

	static const uint8_t test_rax [ 3 ] = { 0x48, 0x85, 0xC0 };
	static const uint8_t test_r15 [ 3 ] = { 0x45, 0x85, 0xFF };
	static const uint8_t compare_two [ 4 ] = { 0x41, 0x83, 0xFF, 0x02 };
	int32_t passed = out.mark ( );

	if ( native ( test ) ) {

		int32_t bail = out.mark ( );

		out.move ( REG_R14, REG_RSP );
		expression ( test, bail );
		out.bytes ( test_rax, 3 );
		out.jump ( CC_EQUAL, false_mark );
		out.jump ( CC_ALWAYS, passed );
		out.bind ( bail );
		out.move ( REG_RSP, REG_R14 );

	}

	call_with ( reinterpret_cast < const void* > ( &jit_bridge::truth ), test, report, true );
	out.bytes ( compare_two, 4 );
	out.jump ( CC_EQUAL, raise_mark );
	out.bytes ( test_r15, 3 );
	out.jump ( CC_EQUAL, false_mark );
	out.bind ( passed );

}

void idc::jit_function_compiler::statement ( int32_t index ) {

	if ( index < 0 )
		return;

	const node& item = at ( index );

	switch ( item.type ) {

		case node_kind::NOTHING:
			return;

		case node_kind::BLOCK:

			for ( int32_t i = 0; i < item.count; i++ )
				statement ( owner.items [ static_cast < size_t > ( item.first + i ) ] );

			return;

		case node_kind::EXPRESSION:
			expression_statement ( item.a );
			return;

		case node_kind::IF_STATEMENT: {

			int32_t other = out.mark ( );
			int32_t finish = out.mark ( );

			condition ( item.a, index, other );
			statement ( item.b );
			out.jump ( CC_ALWAYS, finish );
			out.bind ( other );
			statement ( item.c );
			out.bind ( finish );

			return;

		}

		case node_kind::WHILE_LOOP: {

			jit_loop_marks marks;

			marks.exit = out.mark ( );
			marks.again = out.mark ( );
			out.bind ( marks.again );
			tick ( index );

			if ( item.a >= 0 )
				condition ( item.a, index, marks.exit );

			loops.push ( marks );
			statement ( item.b );
			loops.pop ( );
			out.jump ( CC_ALWAYS, marks.again );
			out.bind ( marks.exit );

			return;

		}

		case node_kind::DO_LOOP: {

			jit_loop_marks marks;
			int32_t top = out.mark ( );

			marks.exit = out.mark ( );
			marks.again = out.mark ( );
			out.bind ( top );
			tick ( index );
			loops.push ( marks );
			statement ( item.a );
			loops.pop ( );
			out.bind ( marks.again );
			condition ( item.b, index, marks.exit );
			out.jump ( CC_ALWAYS, top );
			out.bind ( marks.exit );

			return;

		}

		case node_kind::FOR_LOOP: {

			jit_loop_marks marks;
			int32_t top = out.mark ( );

			if ( item.a >= 0 )
				helper_execute ( item.a );

			marks.exit = out.mark ( );
			marks.again = out.mark ( );
			out.bind ( top );
			tick ( index );

			if ( item.b >= 0 )
				condition ( item.b, index, marks.exit );

			loops.push ( marks );
			statement ( item.d );
			loops.pop ( );
			out.bind ( marks.again );

			if ( item.c >= 0 )
				expression_statement ( item.c );

			out.jump ( CC_ALWAYS, top );
			out.bind ( marks.exit );

			return;

		}

		case node_kind::BREAK_STATEMENT:

			if ( !loops.empty ( ) )
				out.jump ( CC_ALWAYS, loops.back ( ).exit );
			else {

				out.byte ( 0xB8 );
				out.dword ( static_cast < uint32_t > ( flow::BREAK ) );
				out.jump ( CC_ALWAYS, done_mark );

			}

			return;

		case node_kind::CONTINUE_STATEMENT:

			if ( !loops.empty ( ) )
				out.jump ( CC_ALWAYS, loops.back ( ).again );
			else {

				out.byte ( 0xB8 );
				out.dword ( static_cast < uint32_t > ( flow::CONTINUE ) );
				out.jump ( CC_ALWAYS, done_mark );

			}

			return;

		default:
			helper_execute ( index );
			return;

	}

}

bool idc::jit_function_compiler::build ( int32_t body ) {

	static const uint8_t frame_open [ 4 ] = { 0x48, 0x83, 0xEC, 0x28 };
	static const uint8_t frame_close [ 4 ] = { 0x48, 0x83, 0xC4, 0x28 };
	static const uint8_t engine_from_rcx [ 3 ] = { 0x49, 0x89, 0xCC };
	static const uint8_t clear_eax [ 2 ] = { 0x31, 0xC0 };

	raise_mark = out.mark ( );
	done_mark = out.mark ( );
	out.push ( REG_R12 );
	out.push ( REG_R13 );
	out.push ( REG_R14 );
	out.push ( REG_R15 );
	out.bytes ( frame_open, 4 );
	out.bytes ( engine_from_rcx, 3 );
	reload ( );
	statement ( body );
	out.bytes ( clear_eax, 2 );
	out.jump ( CC_ALWAYS, done_mark );
	out.bind ( raise_mark );
	out.byte ( 0xB8 );
	out.dword ( static_cast < uint32_t > ( flow::RAISE ) );
	out.bind ( done_mark );
	out.bytes ( frame_close, 4 );
	out.pop ( REG_R15 );
	out.pop ( REG_R14 );
	out.pop ( REG_R13 );
	out.pop ( REG_R12 );
	out.byte ( 0xC3 );

	return out.finish ( );

}

void idc::engine::release_native ( ) {

	if ( native_block )
		platform::pages_release ( native_block, native_bytes );

	native_block = nullptr;
	native_bytes = 0;
	natives.clear ( );
	jit_used = false;

}

bool idc::engine::compile_native ( ) {

	release_native ( );

#if defined ( _M_X64 ) || defined ( __x86_64__ )

	base::list < uint8_t > code;
	base::list < int32_t > starts;

	for ( int32_t f = 0; f < functions.count ( ); f++ ) {

		jit_function_compiler builder ( *this );

		if ( functions [ static_cast < size_t > ( f ) ].body < 0 || !builder.build ( functions [ static_cast < size_t > ( f ) ].body ) ) {

			starts.push ( -1 );

			continue;

		}

		while ( code.count ( ) & 15 )
			code.push ( 0xCC );

		starts.push ( code.count ( ) );

		for ( uint8_t b : builder.out.code )
			code.push ( b );

	}

	if ( code.empty ( ) )
		return false;

	size_t bytes = static_cast < size_t > ( code.count ( ) );
	void* block = platform::pages_allocate ( bytes );

	if ( !block )
		return false;

	uint8_t* target = static_cast < uint8_t* > ( block );

	for ( size_t i = 0; i < bytes; i++ )
		target [ i ] = code [ i ];

	if ( !platform::pages_protect ( block, bytes, platform::access::READ_EXECUTE ) ) {

		platform::pages_release ( block, bytes );

		return false;

	}

	platform::flush_code ( block, bytes );
	native_block = block;
	native_bytes = bytes;

	for ( int32_t start : starts )
		natives.push ( start < 0 ? nullptr : reinterpret_cast < native_entry > ( target + start ) );

	jit_used = true;

	return true;

#else

	return false;

#endif

}