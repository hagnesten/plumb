#include "decompiler/managed/calls/calls.h"
#include "decompiler/managed/expressions/expressions.h"
#include "decompiler/managed/members/members.h"
#include "decompiler/managed/types/types.h"
#include "loader/binary/binary.h"
#include "loader/clr/references/references.h"

const decompiler::managed::operator_entry decompiler::managed::operators [ 17 ] = {
	{ "op_Addition", op_kind::ADD, false },
	{ "op_Subtraction", op_kind::SUB, false },
	{ "op_Multiply", op_kind::MUL, false },
	{ "op_Division", op_kind::DIV, false },
	{ "op_Modulus", op_kind::REM, false },
	{ "op_BitwiseAnd", op_kind::AND, false },
	{ "op_BitwiseOr", op_kind::OR, false },
	{ "op_ExclusiveOr", op_kind::XOR, false },
	{ "op_LeftShift", op_kind::SHL, false },
	{ "op_RightShift", op_kind::SHR, false },
	{ "op_Equality", op_kind::EQ, false },
	{ "op_Inequality", op_kind::NE, false },
	{ "op_LessThan", op_kind::LT, false },
	{ "op_GreaterThan", op_kind::GT, false },
	{ "op_LessThanOrEqual", op_kind::LE, false },
	{ "op_GreaterThanOrEqual", op_kind::GE, false },
	{ "op_UnaryNegation", op_kind::NEG, true },
};

bool decompiler::managed::delegate_owner ( const method_state& state, uint32_t owner ) {

	if ( !owner )
		return false;

	if ( loader::clr::is_delegate ( *state.source, owner ) )
		return true;

	uint32_t token = owner;

	if ( ( owner >> 24 ) == 0x1B ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;
		bool ok = true;

		if ( !state.source->blob ( state.source->cell ( loader::clr::table::TYPE_SPEC, owner & 0xFFFFFF, 0 ), at, length ) || length < 3 || at [ 0 ] != 0x15 )
			return false;

		const uint8_t* end = at + length;

		at += 2;
		token = coded_type ( loader::clr::compressed ( at, end, ok ) );

		if ( !ok )
			return false;

	}

	if ( ( token >> 24 ) != 0x01 || !same_text_utf8 ( type_space ( *state.source, token ), "System" ) )
		return false;

	const char* name = type_simple ( *state.source, token );

	return starts_utf8 ( name, "Func`" ) || starts_utf8 ( name, "Action" ) || starts_utf8 ( name, "Predicate`" ) || starts_utf8 ( name, "Comparison`" ) || starts_utf8 ( name, "Converter`" ) || starts_utf8 ( name, "EventHandler" ) || same_text_utf8 ( name, "AsyncCallback" );

}

bool decompiler::managed::shared_on_top ( const stack_frame& frame, const method_state& state, int32_t value ) {

	return !frame.values.empty ( ) && frame.values.back ( ) == value && ( state.nodes [ static_cast < size_t > ( value ) ].flags & node_shared );

}

int32_t decompiler::managed::make_element ( method_state& state, const char* name, int32_t skip, int32_t value, uint32_t token ) {

	int32_t made = add_node ( state, node_kind::INTRINSIC );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.name = name;
	item.skip = skip;
	item.a = value;
	item.token = token;

	return made;

}

bool decompiler::managed::add_initializer ( method_state& state, stack_frame& frame, int32_t owner, int32_t element ) {

	il_node& item = state.nodes [ static_cast < size_t > ( owner ) ];

	if ( frame.values.empty ( ) || frame.values.back ( ) != owner )
		return false;

	item.flags |= node_initialized;

	if ( item.c < 0 ) {

		item.c = element;

		return true;

	}

	int32_t at = item.c;

	for ( int32_t guard = 0; state.nodes [ static_cast < size_t > ( at ) ].b >= 0 && guard < 100000; guard++ )
		at = state.nodes [ static_cast < size_t > ( at ) ].b;

	state.nodes [ static_cast < size_t > ( at ) ].b = element;

	return true;

}

bool decompiler::managed::initialize_array ( method_state& state, int32_t array, int32_t field ) {

	const il_node& owner = state.nodes [ static_cast < size_t > ( array ) ];
	const il_node& token = state.nodes [ static_cast < size_t > ( field ) ];

	if ( owner.kind != node_kind::NEW_ARRAY || owner.c >= 0 || token.kind != node_kind::TOKEN || ( token.token >> 24 ) != 0x04 || owner.a < 0 )
		return false;

	const il_node& count_node = state.nodes [ static_cast < size_t > ( owner.a ) ];

	if ( count_node.kind != node_kind::INT || count_node.value < 0 || count_node.value > 4096 )
		return false;

	value_kind kind = token_type ( state, owner.token, -1 ).kind;
	int32_t width = 0;

	switch ( kind ) {

		case value_kind::BOOL:
		case value_kind::INT8:
		case value_kind::UINT8:
			width = 1;
			break;

		case value_kind::CHAR:
		case value_kind::INT16:
		case value_kind::UINT16:
			width = 2;
			break;

		case value_kind::INT32:
		case value_kind::UINT32:
		case value_kind::FLOAT32:
			width = 4;
			break;

		case value_kind::INT64:
		case value_kind::UINT64:
		case value_kind::FLOAT64:
			width = 8;
			break;

		default:
			return false;

	}

	uint64_t address = state.source->field_address ( token.token & 0xFFFFFF );
	uint64_t offset = 0;
	int64_t count = count_node.value;

	if ( !address || !state.file->offset_of ( address, offset ) || offset + static_cast < uint64_t > ( count * width ) > state.file->size )
		return false;

	const uint8_t* data = state.file->data + offset;
	int32_t last = -1;

	for ( int64_t i = 0; i < count; i++ ) {

		uint64_t raw = 0;

		for ( int32_t k = 0; k < width; k++ )
			raw |= static_cast < uint64_t > ( data [ i * width + k ] ) << ( k * 8 );

		int32_t value = -1;

		if ( kind == value_kind::FLOAT32 || kind == value_kind::FLOAT64 ) {

			value = add_node ( state, kind == value_kind::FLOAT32 ? node_kind::FLOAT : node_kind::REAL );
			state.nodes [ static_cast < size_t > ( value ) ].real = kind == value_kind::FLOAT32 ? static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( raw ) ) ) : __builtin_bit_cast ( double, raw );
			state.nodes [ static_cast < size_t > ( value ) ].type = kind_type ( kind );

		} else {

			int64_t number = static_cast < int64_t > ( raw );

			if ( kind == value_kind::INT8 )
				number = static_cast < int8_t > ( raw );
			else if ( kind == value_kind::INT16 )
				number = static_cast < int16_t > ( raw );
			else if ( kind == value_kind::INT32 )
				number = static_cast < int32_t > ( raw );

			value = add_constant ( state, number, kind );

		}

		int32_t element = make_element ( state, nullptr, 0, value, 0 );

		if ( last < 0 )
			state.nodes [ static_cast < size_t > ( array ) ].c = element;
		else
			state.nodes [ static_cast < size_t > ( last ) ].b = element;

		last = element;

	}

	state.nodes [ static_cast < size_t > ( array ) ].flags |= node_initialized;

	return true;

}

void decompiler::managed::pick_shape ( method_state& state, il_node& item, const method_shape& shape, bool is_static ) {

	const char* name = item.member.name;
	bool special = item.member.method >= 0 ? ( item.member.flags & 0x800 ) != 0 : true;

	if ( !special )
		return;

	if ( starts_utf8 ( name, "get_" ) && name [ 4 ] ) {

		if ( shape.count == 0 ) {

			item.shape = call_shape::GETTER;
			item.skip = 4;

		} else if ( ( same_text_utf8 ( name, "get_Item" ) || ( same_text_utf8 ( name, "get_Chars" ) && type_is ( *state.source, item.member.owner, "System", "String" ) ) ) && !is_static )
			item.shape = call_shape::INDEX_GET;

		return;

	}

	if ( starts_utf8 ( name, "set_" ) && name [ 4 ] ) {

		if ( shape.count == 1 ) {

			item.shape = call_shape::SETTER;
			item.skip = 4;

		} else if ( same_text_utf8 ( name, "set_Item" ) && shape.count >= 2 && !is_static )
			item.shape = call_shape::INDEX_SET;

		return;

	}

	if ( starts_utf8 ( name, "add_" ) && shape.count == 1 && name [ 4 ] ) {

		item.shape = call_shape::EVENT_ADD;
		item.skip = 4;

		return;

	}

	if ( starts_utf8 ( name, "remove_" ) && shape.count == 1 && name [ 7 ] ) {

		item.shape = call_shape::EVENT_REMOVE;
		item.skip = 7;

		return;

	}

	if ( starts_utf8 ( name, "op_" ) && is_static ) {

		if ( same_text_utf8 ( name, "op_Implicit" ) && shape.count == 1 ) {

			item.shape = call_shape::IMPLICIT;

			return;

		}

		if ( same_text_utf8 ( name, "op_Explicit" ) && shape.count == 1 ) {

			item.shape = call_shape::EXPLICIT;

			return;

		}

		for ( const operator_entry& entry : operators ) {

			if ( same_text_utf8 ( name, entry.name ) && shape.count == ( entry.unary ? 1 : 2 ) ) {

				item.shape = call_shape::OPERATOR;
				item.op = entry.op;

				return;

			}

		}

	}

}

void decompiler::managed::lower_call ( method_state& state, const cil::instruction& ins, stack_frame& frame, bool virtual_call ) {

	member_ref member;
	method_shape shape;

	if ( !resolve_member ( state, ins.token, member ) || !member_shape ( state, member, shape ) ) {

		state.failed = true;

		return;

	}

	base::list < int32_t > args;

	for ( int32_t i = 0; i < shape.count; i++ )
		args.insert ( 0, pop_value ( state, frame ) );

	int32_t receiver = shape.has_this && !shape.explicit_this ? pop_value ( state, frame ) : -1;

	for ( int32_t i = 0; i < args.count ( ); i++ )
		args [ static_cast < size_t > ( i ) ] = coerce ( state, args [ static_cast < size_t > ( i ) ], shape.params [ i ] );

	bool on_this = receiver >= 0 && state.nodes [ static_cast < size_t > ( receiver ) ].kind == node_kind::SELF;

	if ( on_this && same_text_utf8 ( member.name, ".ctor" ) && state.is_ctor && !args.count ( ) && type_is ( *state.source, member.owner, "System", "Object" ) )
		return;

	if ( !shape.has_this && args.count ( ) == 2 && same_text_utf8 ( member.name, "InitializeArray" ) && type_is ( *state.source, member.owner, "System.Runtime.CompilerServices", "RuntimeHelpers" ) && shared_on_top ( frame, state, args [ 0 ] ) && initialize_array ( state, args [ 0 ], args [ 1 ] ) )
		return;

	if ( receiver >= 0 && shape.result.kind == value_kind::NOTHING && state.nodes [ static_cast < size_t > ( receiver ) ].kind == node_kind::NEW_OBJECT && shared_on_top ( frame, state, receiver ) ) {

		if ( same_text_utf8 ( member.name, "Add" ) && args.count ( ) >= 1 ) {

			int32_t value = args [ 0 ];

			if ( args.count ( ) > 1 ) {

				value = add_node ( state, node_kind::INTRINSIC );
				state.nodes [ static_cast < size_t > ( value ) ].name = "";
				state.nodes [ static_cast < size_t > ( value ) ].first = state.arguments.count ( );
				state.nodes [ static_cast < size_t > ( value ) ].count = args.count ( );

				for ( int32_t arg : args )
					state.arguments.push ( arg );

			}

			if ( add_initializer ( state, frame, receiver, make_element ( state, nullptr, 0, value, 0 ) ) )
				return;

		}

		if ( starts_utf8 ( member.name, "set_" ) && args.count ( ) == 1 && add_initializer ( state, frame, receiver, make_element ( state, member.name, 4, args [ 0 ], 0 ) ) )
			return;

	}

	bool overridden = member.method >= 0 ? ( member.flags & 0x40 ) != 0 : same_text_utf8 ( member.name, state.source->string ( state.source->methods [ static_cast < size_t > ( state.method ) ].name ) );

	if ( on_this && !virtual_call && overridden && !same_owner ( state, member.owner ) && member.owner && !same_text_utf8 ( member.name, ".ctor" ) ) {

		int32_t made = add_node ( state, node_kind::BASE );

		state.nodes [ static_cast < size_t > ( made ) ].type = state.nodes [ static_cast < size_t > ( receiver ) ].type;
		receiver = made;

	}

	int32_t made = add_node ( state, node_kind::CALL );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.a = receiver;
	item.first = state.arguments.count ( );
	item.count = args.count ( );
	item.token = ins.token;
	item.member = member;
	item.name = member.name;
	item.type = shape.result;
	item.target = member_address ( state, member );
	item.flags = virtual_call ? node_virtual : 0;

	for ( int32_t arg : args )
		state.arguments.push ( arg );

	il_node& fixed = state.nodes [ static_cast < size_t > ( made ) ];

	if ( on_this && same_text_utf8 ( member.name, ".ctor" ) )
		fixed.shape = same_owner ( state, member.owner ) ? call_shape::THIS_CTOR : call_shape::BASE_CTOR;
	else
		pick_shape ( state, fixed, shape, receiver < 0 );

	if ( receiver >= 0 && shape.has_this && same_text_utf8 ( member.name, "Invoke" ) && delegate_owner ( state, member.owner ) )
		state.nodes [ static_cast < size_t > ( made ) ].shape = call_shape::INVOKE;

	if ( receiver < 0 && same_text_utf8 ( member.name, "Concat" ) && type_is ( *state.source, member.owner, "System", "String" ) && args.count ( ) >= 2 && args.count ( ) <= 4 ) {

		bool plain = true;

		for ( int32_t arg : args )
			plain = plain && node_value ( state, arg ) != value_kind::ARRAY;

		if ( plain && ( node_value ( state, args [ 0 ] ) == value_kind::STRING || node_value ( state, args [ 1 ] ) == value_kind::STRING ) )
			state.nodes [ static_cast < size_t > ( made ) ].shape = call_shape::CONCAT;

	}

	if ( shape.result.kind == value_kind::NOTHING )
		emit_step ( state, frame, step_kind::EXPRESSION, -1, made, ins.address );
	else
		push_value ( frame, made );

}

void decompiler::managed::lower_new ( method_state& state, const cil::instruction& ins, stack_frame& frame ) {

	member_ref member;
	method_shape shape;

	if ( !resolve_member ( state, ins.token, member ) || !member_shape ( state, member, shape ) ) {

		state.failed = true;

		return;

	}

	base::list < int32_t > args;

	for ( int32_t i = 0; i < shape.count; i++ )
		args.insert ( 0, pop_value ( state, frame ) );

	for ( int32_t i = 0; i < args.count ( ); i++ )
		args [ static_cast < size_t > ( i ) ] = coerce ( state, args [ static_cast < size_t > ( i ) ], shape.params [ i ] );

	int32_t made = add_node ( state, node_kind::NEW_OBJECT );
	sig_type type = token_type ( state, member.owner, -1 );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.first = state.arguments.count ( );
	item.count = args.count ( );
	item.token = member.owner;
	item.member = member;
	item.name = member.name;
	item.type = type;
	item.target = member_address ( state, member );

	if ( args.count ( ) == 2 && state.nodes [ static_cast < size_t > ( args [ 1 ] ) ].kind == node_kind::FUNCTION )
		item.shape = call_shape::DELEGATE;

	for ( int32_t arg : args )
		state.arguments.push ( arg );

	push_value ( frame, made );

}

void decompiler::managed::lower_function ( method_state& state, const cil::instruction& ins, stack_frame& frame, bool virtual_call ) {

	member_ref member;
	int32_t owner = virtual_call ? pop_value ( state, frame ) : -1;

	if ( !resolve_member ( state, ins.token, member ) ) {

		state.failed = true;

		return;

	}

	int32_t made = add_node ( state, node_kind::FUNCTION );
	il_node& item = state.nodes [ static_cast < size_t > ( made ) ];

	item.a = owner;
	item.token = ins.token;
	item.member = member;
	item.name = member.name;
	item.target = member_address ( state, member );
	item.type = kind_type ( value_kind::NATIVE );
	push_value ( frame, made );

}
