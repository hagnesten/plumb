#include "idc/evaluate/evaluate.h"
#include "idc/convert/convert.h"
#include "idc/builtins/language/language.h"

int64_t idc::wrap_add ( int64_t a, int64_t b ) {

	return static_cast < int64_t > ( static_cast < uint64_t > ( a ) + static_cast < uint64_t > ( b ) );

}

int64_t idc::wrap_sub ( int64_t a, int64_t b ) {

	return static_cast < int64_t > ( static_cast < uint64_t > ( a ) - static_cast < uint64_t > ( b ) );

}

int64_t idc::wrap_mul ( int64_t a, int64_t b ) {

	return static_cast < int64_t > ( static_cast < uint64_t > ( a ) * static_cast < uint64_t > ( b ) );

}

idc::value* idc::engine::slot_at ( int64_t slot ) {

	if ( slot >= 0 )
		return slot < stack.count ( ) ? &stack [ static_cast < size_t > ( slot ) ] : nullptr;

	int64_t global = -slot - 1;

	return global < globals.count ( ) ? &globals [ static_cast < size_t > ( global ) ] : nullptr;

}

idc::value* idc::engine::follow ( value* slot ) {

	for ( int32_t guard = 0; slot && slot->type == kind::REFERENCE && guard < 16; guard++ ) {

		value* next = slot_at ( slot->number );

		if ( !next || next == slot )
			break;

		slot = next;

	}

	return slot;

}

idc::value* idc::engine::variable ( const node& at ) {

	if ( at.type == node_kind::GLOBAL )
		return &globals [ static_cast < size_t > ( at.number ) ];

	if ( at.type == node_kind::SELF )
		return &stack [ static_cast < size_t > ( frame ) ];

	return &stack [ static_cast < size_t > ( frame + at.number ) ];

}

idc::value idc::engine::read_variable ( const node& at ) {

	value* slot = follow ( variable ( at ) );

	if ( slot->type == kind::REFERENCE )
		return make_long ( 0 );

	return *slot;

}

idc::value idc::engine::address_of ( const node& at ) {

	value* slot = follow ( variable ( at ) );

	if ( slot >= stack.data ( ) && slot < stack.data ( ) + stack.count ( ) )
		return make_reference ( slot - stack.data ( ) );

	return make_reference ( -( slot - globals.data ( ) ) - 1 );

}

bool idc::engine::store ( int32_t target, const value& item ) {

	const node& at = nodes [ static_cast < size_t > ( target ) ];

	if ( at.type == node_kind::LOCAL || at.type == node_kind::GLOBAL || at.type == node_kind::SELF ) {

		value* slot = follow ( variable ( at ) );

		if ( item.type == kind::REFERENCE && follow ( slot_at ( item.number ) ) == slot )
			return true;

		*slot = item;

		return true;

	}

	if ( at.type == node_kind::MEMBER ) {

		value object = evaluate ( at.a );

		if ( raising )
			return false;

		return set_member ( at, object, key_of ( name_of ( at.text ) ), item );

	}

	if ( at.type != node_kind::INDEX && at.type != node_kind::SLICE )
		return fail ( at, L"Only variables, attributes and slices can be assigned." );

	value holder = evaluate ( at.a );

	if ( raising )
		return false;

	value from = at.b >= 0 ? evaluate ( at.b ) : value ( );

	if ( raising )
		return false;

	value to = at.c >= 0 ? evaluate ( at.c ) : value ( );

	if ( raising )
		return false;

	if ( holder.is_object ( ) ) {

		if ( at.type == node_kind::SLICE )
			return fail ( at, L"Assigning to a slice of an object isn't supported." );

		value key = attribute_key ( from );

		return set_member ( at, holder, key, item );

	}

	if ( !holder.is_text ( ) )
		return fail ( at, L"Only strings and objects can be indexed." );

	int32_t length = holder.length ( );
	int32_t start = 0;
	int32_t end = 0;

	if ( at.type == node_kind::INDEX ) {

		int64_t spot = to_long ( from );

		if ( spot < 0 )
			spot += length;

		if ( spot < 0 || spot > length )
			return fail ( at, L"The string index is out of range." );

		start = static_cast < int32_t > ( spot );
		end = start < length ? start + 1 : start;

	} else
		slice_bounds ( length, at.b >= 0 ? &from : nullptr, at.c >= 0 ? &to : nullptr, start, end );

	base::list < wchar_t > made;
	const wchar_t* chars = holder.chars ( );

	append ( made, chars, start );
	append_text_of ( made, item );
	append ( made, chars + end, length - end );

	const node& base_node = nodes [ static_cast < size_t > ( at.a ) ];

	if ( base_node.type != node_kind::LOCAL && base_node.type != node_kind::GLOBAL && base_node.type != node_kind::MEMBER && base_node.type != node_kind::INDEX && base_node.type != node_kind::SLICE && base_node.type != node_kind::SELF )
		return fail ( at, L"Only a string held in a variable or attribute can be changed." );

	return store ( at.a, make_text ( made.data ( ), made.count ( ) ) );

}

idc::value idc::engine::assignment ( const node& at ) {

	if ( at.op == symbol::ASSIGN ) {

		const node& source = nodes [ static_cast < size_t > ( at.b ) ];
		value item = source.type == node_kind::ADDRESS_OF ? address_of ( nodes [ static_cast < size_t > ( source.a ) ] ) : evaluate ( at.b );

		if ( raising )
			return value ( );

		store ( at.a, item );

		if ( item.type == kind::REFERENCE )
			return read_variable ( nodes [ static_cast < size_t > ( at.a ) ] );

		return raising ? value ( ) : item;

	}

	value old = evaluate ( at.a );

	if ( raising )
		return value ( );

	value right = evaluate ( at.b );

	if ( raising )
		return value ( );

	value made = binary ( at, compound_base ( at.op ), old, right );

	if ( raising )
		return value ( );

	store ( at.a, made );

	return raising ? value ( ) : made;

}

idc::value idc::engine::step ( const node& at, bool prefix ) {

	value old = evaluate ( at.a );

	if ( raising )
		return value ( );

	value made;

	if ( old.is_real ( ) ) {

		base::extended_trouble trouble = base::extended_trouble::CLEAN;

		made = make_real ( base::extended_sum ( old.real, base::extended_one, at.op != symbol::PLUS_PLUS, trouble ) );

		if ( trouble != base::extended_trouble::CLEAN ) {

			fail ( at, L"Floating point operation underflow/overflow" );

			return value ( );

		}

	} else if ( old.is_long ( ) )
		made = make_long ( at.op == symbol::PLUS_PLUS ? wrap_add ( old.number, 1 ) : wrap_sub ( old.number, 1 ) );
	else {

		fail ( at, L"IDC type conversion error" );

		return value ( );

	}

	store ( at.a, made );

	return raising ? value ( ) : ( prefix ? made : old );

}

idc::value idc::engine::unary ( const node& at, symbol op, const value& a ) {

	if ( a.is_real ( ) ) {

		switch ( op ) {

			case symbol::MINUS: return make_real ( base::extended_negate ( a.real ) );

			case symbol::BANG:
			case symbol::TILDE:
				fail ( at, L"IDC type conversion error" );
				return value ( );

			default: return a;

		}

	}

	if ( !a.is_long ( ) && a.type != kind::FUNCTION ) {

		fail ( at, L"IDC type conversion error" );

		return value ( );

	}

	switch ( op ) {

		case symbol::MINUS: return make_long ( wrap_sub ( 0, a.number ) );
		case symbol::BANG: return make_long ( a.number == 0 );
		case symbol::TILDE: return make_long ( ~a.number );
		default: return a;

	}

}

bool idc::engine::compare ( const node& at, symbol op, const value& a, const value& b, bool& out ) {

	int32_t order = 0;

	bool a_zero = a.is_long ( ) && a.number == 0;
	bool b_zero = b.is_long ( ) && b.number == 0;

	if ( ( a.is_text ( ) && ( b.is_text ( ) || b_zero ) ) || ( b.is_text ( ) && a_zero ) ) {

		const wchar_t* x = a.is_text ( ) ? a.chars ( ) : L"";
		const wchar_t* y = b.is_text ( ) ? b.chars ( ) : L"";
		int32_t left = a.is_text ( ) ? a.length ( ) : 0;
		int32_t right = b.is_text ( ) ? b.length ( ) : 0;
		int32_t i = 0;

		while ( i < left && i < right && x [ i ] == y [ i ] )
			i++;

		if ( i < left && i < right )
			order = x [ i ] < y [ i ] ? -1 : 1;
		else
			order = left < right ? -1 : ( left > right ? 1 : 0 );

	} else if ( a.is_object ( ) || b.is_object ( ) ) {

		if ( op != symbol::EQUAL && op != symbol::NOT_EQUAL )
			return fail ( at, L"IDC type conversion error" );

		bool same = a.is_object ( ) && b.is_object ( ) && a.object == b.object;

		out = op == symbol::EQUAL ? same : !same;

		return true;

	} else if ( a.is_real ( ) || b.is_real ( ) ) {

		order = base::extended_compare ( to_real ( a ), to_real ( b ) );

	} else {

		int64_t x = to_long ( a );
		int64_t y = to_long ( b );

		order = x < y ? -1 : ( x > y ? 1 : 0 );

	}

	switch ( op ) {

		case symbol::EQUAL: out = order == 0; break;
		case symbol::NOT_EQUAL: out = order != 0; break;
		case symbol::LESS: out = order < 0; break;
		case symbol::GREATER: out = order > 0; break;
		case symbol::LESS_EQUAL: out = order <= 0; break;
		default: out = order >= 0; break;

	}

	return true;

}

idc::value idc::engine::binary ( const node& at, symbol op, const value& a, const value& b ) {

	if ( op == symbol::EQUAL || op == symbol::NOT_EQUAL || op == symbol::LESS || op == symbol::GREATER || op == symbol::LESS_EQUAL || op == symbol::GREATER_EQUAL ) {

		bool out = false;

		if ( !compare ( at, op, a, b, out ) )
			return value ( );

		return make_long ( out );

	}

	if ( op == symbol::PLUS ) {

		if ( a.is_object ( ) && b.is_object ( ) ) {

			value made = make_object ( a.object->owner );

			for ( const attribute& entry : a.object->attributes )
				set_attribute ( made.object, entry.key, entry.item );

			for ( const attribute& entry : b.object->attributes )
				set_attribute ( made.object, entry.key, entry.item );

			return made;

		}

		if ( a.is_text ( ) ) {

			if ( b.is_object ( ) ) {

				fail ( at, L"IDC type conversion error" );

				return value ( );

			}

			base::list < wchar_t > joined;

			append ( joined, a.chars ( ), a.length ( ) );
			append_text_of ( joined, b );

			return make_text ( joined.data ( ), joined.count ( ) );

		}

		if ( b.is_text ( ) && a.is_long ( ) && a.number == 0 )
			return b;

	}

	if ( op == symbol::MINUS && a.is_object ( ) && b.is_object ( ) ) {

		value made = make_object ( a.object->owner );

		for ( const attribute& entry : a.object->attributes ) {

			bool found = false;

			find_attribute ( b.object, entry.key, found );

			if ( !found )
				set_attribute ( made.object, entry.key, entry.item );

		}

		return made;

	}

	if ( a.is_object ( ) || b.is_object ( ) ) {

		fail ( at, L"IDC type conversion error" );

		return value ( );

	}

	if ( a.is_real ( ) || b.is_real ( ) ) {

		base::extended x = to_real ( a );
		base::extended y = to_real ( b );
		base::extended_trouble trouble = base::extended_trouble::CLEAN;
		base::extended made;

		switch ( op ) {

			case symbol::PLUS: made = base::extended_add ( x, y, trouble ); break;
			case symbol::MINUS: made = base::extended_subtract ( x, y, trouble ); break;
			case symbol::STAR: made = base::extended_multiply ( x, y, trouble ); break;

			case symbol::SLASH:

				if ( base::extended_is_zero ( y ) ) {

					fail ( at, L"Zero divide" );

					return value ( );

				}

				made = base::extended_divide ( x, y, trouble );

				break;

			default:
				fail ( at, L"IDC type conversion error" );
				return value ( );

		}

		if ( trouble != base::extended_trouble::CLEAN ) {

			fail ( at, L"Floating point operation underflow/overflow" );

			return value ( );

		}

		return make_real ( made );

	}

	int64_t x = to_long ( a );
	int64_t y = to_long ( b );

	switch ( op ) {

		case symbol::PLUS: return make_long ( wrap_add ( x, y ) );
		case symbol::MINUS: return make_long ( wrap_sub ( x, y ) );
		case symbol::STAR: return make_long ( wrap_mul ( x, y ) );

		case symbol::SLASH:
		case symbol::PERCENT:

			if ( y == 0 ) {

				fail ( at, L"Zero divide" );

				return value ( );

			}

			if ( y == -1 )
				return make_long ( op == symbol::SLASH ? wrap_sub ( 0, x ) : 0 );

			return make_long ( op == symbol::SLASH ? x / y : x % y );

		case symbol::AMP: return make_long ( x & y );
		case symbol::PIPE: return make_long ( x | y );
		case symbol::CARET: return make_long ( x ^ y );
		case symbol::SHIFT_LEFT: return make_long ( static_cast < int64_t > ( static_cast < uint64_t > ( x ) << ( y & 63 ) ) );
		case symbol::SHIFT_RIGHT: return make_long ( x >> ( y & 63 ) );
		default: return make_long ( 0 );

	}

}

idc::value idc::engine::evaluate ( int32_t index ) {

	const node& at = nodes [ static_cast < size_t > ( index ) ];

	switch ( at.type ) {

		case node_kind::NUMBER:
			return make_long ( at.number );

		case node_kind::DECIMAL:
			return make_real ( at.real );

		case node_kind::STRING:
			return make_text ( name_of ( at.text ), name_length ( at.text ) );

		case node_kind::LOCAL:
		case node_kind::GLOBAL:
		case node_kind::SELF:
			return read_variable ( at );

		case node_kind::FUNCTION_NAME:
			return make_function ( at.number );

		case node_kind::BUILTIN_NAME:
			return make_function ( -at.number - 1 );

		case node_kind::CLASS_NAME:
			fail ( at, L"A class name can only be called, to make a new object." );
			return value ( );

		case node_kind::NAME: {

			base::writer message;

			message.add ( L"Variable '" ).add ( name_of ( at.text ) ).add ( L"' is undefined." );
			fail ( at, message.text ( ) );

			return value ( );

		}

		case node_kind::UNARY: {

			value inner = evaluate ( at.a );

			if ( raising )
				return value ( );

			return unary ( at, at.op, inner );

		}

		case node_kind::PREFIX:
			return step ( at, true );

		case node_kind::POSTFIX:
			return step ( at, false );

		case node_kind::BINARY: {

			value left = evaluate ( at.a );

			if ( raising )
				return value ( );

			if ( at.op == symbol::AND_AND || at.op == symbol::OR_OR ) {

				if ( left.is_real ( ) ) {

					fail ( at, L"IDC type conversion error" );

					return value ( );

				}

				bool truth = truthy ( left );

				if ( at.op == symbol::AND_AND ? !truth : truth )
					return make_long ( truth );

				value right = evaluate ( at.b );

				if ( raising )
					return value ( );

				if ( right.is_real ( ) ) {

					fail ( at, L"IDC type conversion error" );

					return value ( );

				}

				return make_long ( truthy ( right ) );

			}

			value right = evaluate ( at.b );

			if ( raising )
				return value ( );

			return binary ( at, at.op, left, right );

		}

		case node_kind::TERNARY: {

			value test = evaluate ( at.a );

			if ( raising )
				return value ( );

			if ( test.is_real ( ) ) {

				fail ( at, L"IDC type conversion error" );

				return value ( );

			}

			return evaluate ( truthy ( test ) ? at.b : at.c );

		}

		case node_kind::ASSIGNMENT:
			return assignment ( at );

		case node_kind::SEQUENCE:

			evaluate ( at.a );

			if ( raising )
				return value ( );

			return evaluate ( at.b );

		case node_kind::CALL:
			return evaluate_call ( at );

		case node_kind::METHOD_CALL:
			return method_call ( at );

		case node_kind::SCOPED_CALL:
			return scoped_call ( at );

		case node_kind::MEMBER: {

			value object = evaluate ( at.a );

			if ( raising )
				return value ( );

			return member ( at, object, key_of ( name_of ( at.text ) ) );

		}

		case node_kind::INDEX: {

			value target = evaluate ( at.a );

			if ( raising )
				return value ( );

			value spot = evaluate ( at.b );

			if ( raising )
				return value ( );

			return index_of ( at, target, spot );

		}

		case node_kind::SLICE: {

			value target = evaluate ( at.a );

			if ( raising )
				return value ( );

			value from = at.b >= 0 ? evaluate ( at.b ) : value ( );

			if ( raising )
				return value ( );

			value to = at.c >= 0 ? evaluate ( at.c ) : value ( );

			if ( raising )
				return value ( );

			return slice_of ( at, target, at.b >= 0 ? &from : nullptr, at.c >= 0 ? &to : nullptr );

		}

		case node_kind::ADDRESS_OF:
			return address_of ( nodes [ static_cast < size_t > ( at.a ) ] );

		case node_kind::OBJECT_LITERAL:
		case node_kind::ARRAY_LITERAL: {

			value made = make_object ( -1 );
			bool array = at.type == node_kind::ARRAY_LITERAL;

			for ( int32_t i = 0; i < at.count; i += array ? 1 : 2 ) {

				value key = array ? make_long ( i ) : evaluate ( items [ static_cast < size_t > ( at.first + i ) ] );
				value item = evaluate ( items [ static_cast < size_t > ( at.first + i + ( array ? 0 : 1 ) ) ] );

				if ( raising )
					return value ( );

				set_attribute ( made.object, key, item );

			}

			return made;

		}

		default:
			fail ( at, L"This can't be used as a value." );
			return value ( );

	}

}
