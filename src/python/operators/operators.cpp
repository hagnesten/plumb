#include "python/operators/operators.h"
#include "python/dict/dict.h"
#include "python/floats/floats.h"
#include "python/tree/tree.h"

int32_t python::dunder_for ( op mark ) {

	switch ( mark ) {

		case op::PLUS:
			return W_D_ADD;

		case op::MINUS:
			return W_D_SUB;

		case op::STAR:
			return W_D_MUL;

		case op::SLASH:
			return W_D_TRUEDIV;

		case op::DOUBLE_SLASH:
			return W_D_FLOORDIV;

		case op::PERCENT:
			return W_D_MOD;

		case op::DOUBLE_STAR:
			return W_D_POW;

		case op::AMPERSAND:
			return W_D_AND;

		case op::PIPE:
			return W_D_OR;

		case op::CARET:
			return W_D_XOR;

		case op::SHIFT_LEFT:
			return W_D_LSHIFT;

		case op::SHIFT_RIGHT:
			return W_D_RSHIFT;

		case op::AT:
			return W_D_MATMUL;

		case op::LESS:
			return W_D_LT;

		case op::LESS_EQUAL:
			return W_D_LE;

		case op::GREATER:
			return W_D_GT;

		case op::GREATER_EQUAL:
			return W_D_GE;

		default:
			return -1;

	}

}

int32_t python::reflected_for ( op mark ) {

	switch ( mark ) {

		case op::PLUS:
			return W_D_RADD;

		case op::MINUS:
			return W_D_RSUB;

		case op::STAR:
			return W_D_RMUL;

		case op::LESS:
			return W_D_GT;

		case op::LESS_EQUAL:
			return W_D_GE;

		case op::GREATER:
			return W_D_LT;

		case op::GREATER_EQUAL:
			return W_D_LE;

		default:
			return -1;

	}

}

const wchar_t* python::operator_text ( op mark ) {

	switch ( mark ) {

		case op::PLUS:
			return L"+";

		case op::MINUS:
			return L"-";

		case op::STAR:
			return L"*";

		case op::SLASH:
			return L"/";

		case op::DOUBLE_SLASH:
			return L"//";

		case op::PERCENT:
			return L"%";

		case op::DOUBLE_STAR:
			return L"** or pow()";

		case op::AMPERSAND:
			return L"&";

		case op::PIPE:
			return L"|";

		case op::CARET:
			return L"^";

		case op::SHIFT_LEFT:
			return L"<<";

		case op::SHIFT_RIGHT:
			return L">>";

		case op::AT:
			return L"@";

		case op::LESS:
			return L"<";

		case op::LESS_EQUAL:
			return L"<=";

		case op::GREATER:
			return L">";

		case op::GREATER_EQUAL:
			return L">=";

		case op::TILDE:
			return L"~";

		default:
			return L"?";

	}

}

int64_t python::range_length ( int64_t start, int64_t stop, int64_t step ) {

	if ( step > 0 )
		return start < stop ? static_cast < int64_t > ( ( static_cast < uint64_t > ( stop ) - static_cast < uint64_t > ( start ) - 1 ) / static_cast < uint64_t > ( step ) + 1 ) : 0;

	return start > stop ? static_cast < int64_t > ( ( static_cast < uint64_t > ( start ) - static_cast < uint64_t > ( stop ) - 1 ) / ( static_cast < uint64_t > ( 0 ) - static_cast < uint64_t > ( step ) ) + 1 ) : 0;

}

bool python::text_equal ( const str_object* a, const str_object* b ) {

	if ( a == b )
		return true;

	if ( a->size ( ) != b->size ( ) )
		return false;

	if ( a->hashed && b->hashed && a->hash != b->hash )
		return false;

	return __builtin_memcmp ( a->text ( ), b->text ( ), static_cast < size_t > ( a->size ( ) ) * sizeof ( wchar_t ) ) == 0;

}

bool python::interpreter::operand_error ( op mark, const value& a, const value& b, bool comparison ) {

	base::list < wchar_t > text;
	const wchar_t* parts [ 7 ] = { comparison ? L"'" : L"unsupported operand type(s) for ", operator_text ( mark ), comparison ? L"' not supported between instances of '" : L": '", type_name ( a ), L"' and '", type_name ( b ), L"'" };

	for ( const wchar_t* part : parts ) {

		for ( int32_t i = 0; part [ i ]; i++ )
			text.push ( part [ i ] );

	}

	text.push ( 0 );

	return type_error ( text.data ( ) );

}

python::value python::interpreter::class_of ( const value& item ) {

	int32_t name = W_NONE_TYPE;

	switch ( item.tag ) {

		case kind::BOOL:
			name = W_BOOL;
			break;

		case kind::INT:
			name = W_INT;
			break;

		case kind::FLOAT:
			name = W_FLOAT;
			break;

		case kind::OBJECT:

			switch ( item.item->type ) {

				case shape::BIG:
					name = W_INT;
					break;

				case shape::STR:
					name = W_STR;
					break;

				case shape::BYTES:
					name = W_BYTES;
					break;

				case shape::LIST:
					name = W_LIST;
					break;

				case shape::TUPLE:
					name = W_TUPLE;
					break;

				case shape::DICT:
					name = W_DICT;
					break;

				case shape::SET:
					name = W_SET;
					break;

				case shape::FUNCTION:
					name = W_FUNCTION;
					break;

				case shape::BUILTIN:
					name = W_BUILTIN;
					break;

				case shape::CLASS:
					name = W_TYPE;
					break;

				case shape::INSTANCE:
					return as_instance ( item )->owner;

				case shape::METHOD:
					name = W_METHOD;
					break;

				case shape::RANGE:
					name = W_RANGE;
					break;

				case shape::ITERATOR:
					name = W_ITERATOR;
					break;

				case shape::GENERATOR:
					name = W_GENERATOR;
					break;

				case shape::MODULE:
					name = W_MODULE;
					break;

				case shape::SLICE:
					name = W_SLICE;
					break;

				case shape::WRAPPER: {

					wrap mode_kind = static_cast < wrapper_object* > ( item.item )->mode;

					name = mode_kind == wrap::STATIC ? W_STATICMETHOD : ( mode_kind == wrap::CLASS ? W_CLASSMETHOD : W_PROPERTY );

					break;

				}

				case shape::SUPER:
					name = W_SUPER;
					break;

				default:
					name = W_OBJECT;
					break;

			}

			break;

		default:
			break;

	}

	return natives [ static_cast < size_t > ( name ) ];

}

bool python::interpreter::is_subclass ( const value& owner, const value& base_class ) const {

	if ( !owner.is ( shape::CLASS ) || !base_class.is ( shape::CLASS ) )
		return false;

	const object* wanted = base_class.item;

	for ( const class_object* at = as_class ( owner ); at; ) {

		if ( at == wanted )
			return true;

		if ( !at->base.is ( shape::CLASS ) )
			break;

		at = as_class ( at->base );

	}

	return false;

}

bool python::interpreter::is_instance ( const value& item, const value& owner ) {

	value made = class_of ( item );

	return is_subclass ( made, owner );

}

const wchar_t* python::interpreter::type_name ( const value& item ) {

	value owner = class_of ( item );

	return as_str ( as_class ( owner )->name )->text ( );

}

bool python::interpreter::is_integer ( const value& item ) const {

	return item.tag == kind::INT || item.tag == kind::BOOL || item.is ( shape::BIG );

}

bool python::interpreter::is_number ( const value& item ) const {

	return is_integer ( item ) || item.tag == kind::FLOAT;

}

bool python::interpreter::to_big ( const value& item, big& out ) const {

	if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

		big_from_signed ( out, item.number );

		return true;

	}

	if ( item.is ( shape::BIG ) ) {

		out.limbs = as_big ( item )->number.limbs;
		out.negative = as_big ( item )->number.negative;

		return true;

	}

	return false;

}

python::value python::interpreter::big_value ( big& number ) {

	int64_t small = 0;

	big_trim ( number );

	if ( big_fits ( number, small ) )
		return value::integer ( small );

	big_object* made = new_big ( memory );

	made->number.limbs = base::move ( number.limbs );
	made->number.negative = number.negative;

	return value::adopt ( made );

}

bool python::interpreter::to_float ( const value& item, double& out ) {

	if ( item.tag == kind::FLOAT ) {

		out = item.decimal;

		return true;

	}

	if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

		out = static_cast < double > ( item.number );

		return true;

	}

	if ( item.is ( shape::BIG ) ) {

		out = big_to_double ( as_big ( item )->number );

		if ( !float_finite ( out ) )
			return raise_text ( W_OVERFLOW_ERROR, L"int too large to convert to float" );

		return true;

	}

	return type_error ( L"must be real number, not ", type_name ( item ) );

}

bool python::interpreter::index_of ( const value& item, int64_t& out ) {

	if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

		out = item.number;

		return true;

	}

	if ( item.is ( shape::BIG ) )
		return raise_text ( W_INDEX_ERROR, L"cannot fit 'int' into an index-sized integer" );

	return type_error ( L"'", type_name ( item ), L"' object cannot be interpreted as an integer" );

}

bool python::interpreter::sequence_index ( const value& key, int64_t length, int64_t& out ) {

	if ( !index_of ( key, out ) )
		return false;

	if ( out < 0 )
		out += length;

	return true;

}

bool python::interpreter::truthy ( const value& item, bool& out ) {

	switch ( item.tag ) {

		case kind::EMPTY:
		case kind::NONE:
			out = false;
			return true;

		case kind::BOOL:
		case kind::INT:
			out = item.number != 0;
			return true;

		case kind::FLOAT:
			out = item.decimal != 0.0;
			return true;

		default:
			break;

	}

	switch ( item.item->type ) {

		case shape::BIG:
			out = !big_zero ( as_big ( item )->number );
			return true;

		case shape::STR:
			out = as_str ( item )->size ( ) > 0;
			return true;

		case shape::BYTES:
			out = !as_bytes ( item )->data.empty ( );
			return true;

		case shape::LIST:
		case shape::TUPLE:
			out = !as_sequence ( item )->items.empty ( );
			return true;

		case shape::DICT:
		case shape::SET:
			out = as_dict ( item )->map.live > 0;
			return true;

		case shape::RANGE: {

			range_object* r = static_cast < range_object* > ( item.item );

			out = range_length ( r->start, r->stop, r->step ) > 0;

			return true;

		}

		case shape::INSTANCE: {

			value result;
			bool found = false;
			arguments none;

			if ( !dunder ( item, W_D_BOOL, none, result, found ) )
				return false;

			if ( found ) {

				if ( result.tag != kind::BOOL )
					return type_error ( L"__bool__ should return bool" );

				out = result.number != 0;

				return true;

			}

			if ( !dunder ( item, W_D_LEN, none, result, found ) )
				return false;

			if ( found ) {

				int64_t size = 0;

				if ( !index_of ( result, size ) )
					return false;

				out = size != 0;

				return true;

			}

			out = true;

			return true;

		}

		default:
			out = true;
			return true;

	}

}

bool python::interpreter::equal ( const value& a, const value& b, bool& out ) {

	if ( a.tag == kind::FLOAT && b.tag == kind::FLOAT ) {

		out = a.decimal == b.decimal;

		return true;

	}

	if ( same_identity ( a, b ) ) {

		out = true;

		return true;

	}

	if ( is_number ( a ) && is_number ( b ) ) {

		if ( ( a.tag == kind::INT || a.tag == kind::BOOL ) && ( b.tag == kind::INT || b.tag == kind::BOOL ) ) {

			out = a.number == b.number;

			return true;

		}

		if ( a.tag == kind::FLOAT || b.tag == kind::FLOAT ) {

			double real_value = a.tag == kind::FLOAT ? a.decimal : b.decimal;
			const value& other = a.tag == kind::FLOAT ? b : a;

			if ( other.tag == kind::FLOAT ) {

				out = a.decimal == b.decimal;

				return true;

			}

			if ( !float_finite ( real_value ) || float_trunc ( real_value ) != real_value ) {

				out = false;

				return true;

			}

			big x;
			big y;

			big_from_double ( x, real_value );
			to_big ( other, y );
			out = big_compare ( x, y ) == 0;

			return true;

		}

		big x;
		big y;

		to_big ( a, x );
		to_big ( b, y );
		out = big_compare ( x, y ) == 0;

		return true;

	}

	out = false;

	if ( a.tag != kind::OBJECT || b.tag != kind::OBJECT ) {

		if ( b.is ( shape::INSTANCE ) ) {

			value result;
			bool found = false;

			if ( !dunder_one ( b, W_D_EQ, a, result, found ) )
				return false;

			if ( found )
				return truthy ( result, out );

		}

		return true;

	}

	shape left = a.item->type;
	shape right = b.item->type;

	if ( left == shape::INSTANCE || right == shape::INSTANCE ) {

		value result;
		bool found = false;

		if ( left == shape::INSTANCE ) {

			if ( !dunder_one ( a, W_D_EQ, b, result, found ) )
				return false;

			if ( found )
				return truthy ( result, out );

		}

		if ( right == shape::INSTANCE ) {

			if ( !dunder_one ( b, W_D_EQ, a, result, found ) )
				return false;

			if ( found )
				return truthy ( result, out );

		}

		out = false;

		return true;

	}

	if ( left != right && !( ( left == shape::DICT || left == shape::SET ) && left == right ) ) {

		out = false;

		return true;

	}

	switch ( left ) {

		case shape::STR:
			out = text_equal ( as_str ( a ), as_str ( b ) );
			return true;

		case shape::BYTES: {

			const bytes_object* x = as_bytes ( a );
			const bytes_object* y = as_bytes ( b );

			out = x->data.count ( ) == y->data.count ( ) && ( x->data.empty ( ) || __builtin_memcmp ( x->data.data ( ), y->data.data ( ), x->data.size ( ) ) == 0 );

			return true;

		}

		case shape::LIST:
		case shape::TUPLE: {

			const sequence_object* x = as_sequence ( a );
			const sequence_object* y = as_sequence ( b );

			if ( x->items.count ( ) != y->items.count ( ) ) {

				out = false;

				return true;

			}

			for ( int32_t i = 0; i < x->items.count ( ); i++ ) {

				value p = x->items [ static_cast < size_t > ( i ) ];
				value q = y->items [ static_cast < size_t > ( i ) ];
				bool same = false;

				if ( !equal ( p, q, same ) )
					return false;

				if ( !same ) {

					out = false;

					return true;

				}

				if ( i >= x->items.count ( ) || i >= y->items.count ( ) )
					break;

			}

			out = x->items.count ( ) == y->items.count ( );

			return true;

		}

		case shape::DICT:
		case shape::SET: {

			const table& x = as_dict ( a )->map;
			const table& y = as_dict ( b )->map;

			if ( x.live != y.live ) {

				out = false;

				return true;

			}

			for ( int32_t i = 0; i < x.entries.count ( ); i++ ) {

				const entry& item = x.entries [ static_cast < size_t > ( i ) ];

				if ( item.key.empty ( ) )
					continue;

				value key = item.key;
				value mine = item.item;
				value theirs;
				bool found = false;

				if ( !table_get ( y, key, theirs, found ) )
					return false;

				if ( !found ) {

					out = false;

					return true;

				}

				if ( left == shape::DICT ) {

					bool same = false;

					if ( !equal ( mine, theirs, same ) )
						return false;

					if ( !same ) {

						out = false;

						return true;

					}

				}

			}

			out = true;

			return true;

		}

		case shape::RANGE: {

			const range_object* x = static_cast < const range_object* > ( a.item );
			const range_object* y = static_cast < const range_object* > ( b.item );
			int64_t n = range_length ( x->start, x->stop, x->step );

			out = n == range_length ( y->start, y->stop, y->step ) && ( n == 0 || ( x->start == y->start && ( n == 1 || x->step == y->step ) ) );

			return true;

		}

		case shape::METHOD: {

			const method_object* x = static_cast < const method_object* > ( a.item );
			const method_object* y = static_cast < const method_object* > ( b.item );

			out = same_identity ( x->function, y->function ) && same_identity ( x->self, y->self );

			return true;

		}

		default:
			out = false;
			return true;

	}

}

bool python::interpreter::compare ( op mark, const value& a, const value& b, bool& out ) {

	int32_t order = 0;
	bool ordered = false;

	if ( is_number ( a ) && is_number ( b ) ) {

		if ( ( a.tag == kind::INT || a.tag == kind::BOOL ) && ( b.tag == kind::INT || b.tag == kind::BOOL ) )
			order = a.number < b.number ? -1 : ( a.number > b.number ? 1 : 0 );
		else if ( a.tag == kind::FLOAT || b.tag == kind::FLOAT ) {

			double x = 0.0;
			double y = 0.0;

			if ( !to_float ( a, x ) || !to_float ( b, y ) )
				return false;

			if ( float_nan ( x ) || float_nan ( y ) ) {

				out = false;

				return true;

			}

			order = x < y ? -1 : ( x > y ? 1 : 0 );

		} else {

			big x;
			big y;

			to_big ( a, x );
			to_big ( b, y );
			order = big_compare ( x, y );

		}

		ordered = true;

	} else if ( a.is ( shape::STR ) && b.is ( shape::STR ) ) {

		const str_object* x = as_str ( a );
		const str_object* y = as_str ( b );
		int32_t shortest = x->size ( ) < y->size ( ) ? x->size ( ) : y->size ( );

		for ( int32_t i = 0; i < shortest && order == 0; i++ ) {

			wchar_t p = x->chars [ static_cast < size_t > ( i ) ];
			wchar_t q = y->chars [ static_cast < size_t > ( i ) ];

			order = p < q ? -1 : ( p > q ? 1 : 0 );

		}

		if ( order == 0 )
			order = x->size ( ) < y->size ( ) ? -1 : ( x->size ( ) > y->size ( ) ? 1 : 0 );

		ordered = true;

	} else if ( a.is ( shape::BYTES ) && b.is ( shape::BYTES ) ) {

		const bytes_object* x = as_bytes ( a );
		const bytes_object* y = as_bytes ( b );
		int32_t shortest = x->data.count ( ) < y->data.count ( ) ? x->data.count ( ) : y->data.count ( );

		for ( int32_t i = 0; i < shortest && order == 0; i++ ) {

			uint8_t p = x->data [ static_cast < size_t > ( i ) ];
			uint8_t q = y->data [ static_cast < size_t > ( i ) ];

			order = p < q ? -1 : ( p > q ? 1 : 0 );

		}

		if ( order == 0 )
			order = x->data.count ( ) < y->data.count ( ) ? -1 : ( x->data.count ( ) > y->data.count ( ) ? 1 : 0 );

		ordered = true;

	} else if ( ( a.is ( shape::LIST ) && b.is ( shape::LIST ) ) || ( a.is ( shape::TUPLE ) && b.is ( shape::TUPLE ) ) ) {

		const sequence_object* x = as_sequence ( a );
		const sequence_object* y = as_sequence ( b );

		for ( int32_t i = 0; i < x->items.count ( ) && i < y->items.count ( ); i++ ) {

			value p = x->items [ static_cast < size_t > ( i ) ];
			value q = y->items [ static_cast < size_t > ( i ) ];
			bool same = false;

			if ( !equal ( p, q, same ) )
				return false;

			if ( !same )
				return compare ( mark, p, q, out );

		}

		int32_t n = x->items.count ( );
		int32_t m = y->items.count ( );

		order = n < m ? -1 : ( n > m ? 1 : 0 );
		ordered = true;

	} else if ( a.is ( shape::SET ) && b.is ( shape::SET ) ) {

		const table& x = as_dict ( a )->map;
		const table& y = as_dict ( b )->map;
		bool inside = true;

		const table& small = ( mark == op::LESS || mark == op::LESS_EQUAL ) ? x : y;
		const table& large = ( mark == op::LESS || mark == op::LESS_EQUAL ) ? y : x;

		for ( const entry& item : small.entries ) {

			if ( item.key.empty ( ) )
				continue;

			bool found = false;

			if ( !table_has ( large, item.key, found ) )
				return false;

			if ( !found ) {

				inside = false;

				break;

			}

		}

		out = inside && ( ( mark == op::LESS_EQUAL || mark == op::GREATER_EQUAL ) || small.live < large.live );

		return true;

	}

	if ( ordered ) {

		switch ( mark ) {

			case op::LESS:
				out = order < 0;
				break;

			case op::LESS_EQUAL:
				out = order <= 0;
				break;

			case op::GREATER:
				out = order > 0;
				break;

			default:
				out = order >= 0;
				break;

		}

		return true;

	}

	value result;
	bool found = false;

	if ( a.is ( shape::INSTANCE ) ) {

		if ( !dunder_one ( a, dunder_for ( mark ), b, result, found ) )
			return false;

		if ( found )
			return truthy ( result, out );

	}

	if ( b.is ( shape::INSTANCE ) ) {

		if ( !dunder_one ( b, reflected_for ( mark ), a, result, found ) )
			return false;

		if ( found )
			return truthy ( result, out );

	}

	return operand_error ( mark, a, b, true );

}

bool python::interpreter::float_arithmetic ( op mark, double x, double y, value& out ) {

	switch ( mark ) {

		case op::PLUS:
			out = value::real ( x + y );
			return true;

		case op::MINUS:
			out = value::real ( x - y );
			return true;

		case op::STAR:
			out = value::real ( x * y );
			return true;

		case op::SLASH:

			if ( y == 0.0 )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			out = value::real ( x / y );

			return true;

		case op::DOUBLE_SLASH:
		case op::PERCENT: {

			if ( y == 0.0 )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			double remainder = float_fmod ( x, y );
			double division = ( x - remainder ) / y;

			if ( remainder != 0.0 ) {

				if ( ( y < 0.0 ) != ( remainder < 0.0 ) ) {

					remainder += y;
					division -= 1.0;

				}

			} else
				remainder = signed_zero ( y < 0.0 );

			double floored = 0.0;

			if ( division != 0.0 ) {

				floored = float_floor ( division );

				if ( division - floored > 0.5 )
					floored += 1.0;

			} else
				floored = signed_zero ( ( x / y ) < 0.0 );

			out = value::real ( mark == op::PERCENT ? remainder : floored );

			return true;

		}

		case op::DOUBLE_STAR: {

			if ( x == 0.0 && y < 0.0 )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"zero to a negative power" );

			if ( x < 0.0 && float_trunc ( y ) != y )
				return raise_text ( W_VALUE_ERROR, L"complex results are not supported" );

			out = value::real ( float_power ( x, y ) );

			return true;

		}

		default:
			return type_error ( L"unsupported operand type(s) for ", operator_text ( mark ), L": 'float'" );

	}

}

bool python::interpreter::big_arithmetic ( op mark, const value& a, const value& b, value& out ) {

	big x;
	big y;
	big result;

	to_big ( a, x );
	to_big ( b, y );

	switch ( mark ) {

		case op::PLUS:
			big_add ( result, x, y );
			break;

		case op::MINUS:
			big_subtract ( result, x, y );
			break;

		case op::STAR:
			big_multiply ( result, x, y );
			break;

		case op::DOUBLE_SLASH:
		case op::PERCENT: {

			big rest;

			if ( !big_divide ( result, rest, x, y ) )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			if ( mark == op::PERCENT ) {

				result.limbs = base::move ( rest.limbs );
				result.negative = rest.negative;

			}

			break;

		}

		case op::SLASH: {

			if ( big_zero ( y ) )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			bool negative = x.negative != y.negative;

			x.negative = false;
			y.negative = false;

			int64_t shift = big_bit_length ( y ) - big_bit_length ( x ) + 66;

			if ( shift < 0 )
				shift = 0;

			big quotient;
			big rest;

			big_shift_left ( x, x, shift );
			big_divide_magnitude ( quotient, rest, x, y );
			big_trim ( quotient );
			big_trim ( rest );

			double made = compose_double ( quotient, -shift, !big_zero ( rest ), negative );

			if ( !float_finite ( made ) )
				return raise_text ( W_OVERFLOW_ERROR, L"integer division result too large for a float" );

			out = value::real ( made );

			return true;

		}

		case op::DOUBLE_STAR: {

			if ( y.negative ) {

				double p = 0.0;
				double q = 0.0;

				if ( !to_float ( a, p ) || !to_float ( b, q ) )
					return false;

				return float_arithmetic ( op::DOUBLE_STAR, p, q, out );

			}

			int64_t exponent = 0;

			if ( !big_fits ( y, exponent ) || ( big_bit_length ( x ) > 1 && big_bit_length ( x ) * exponent > 64000000 ) )
				return raise_text ( W_OVERFLOW_ERROR, L"exponent too large" );

			big_power ( result, x, static_cast < uint64_t > ( exponent ) );

			break;

		}

		case op::SHIFT_LEFT:
		case op::SHIFT_RIGHT: {

			int64_t count = 0;

			if ( y.negative )
				return raise_text ( W_VALUE_ERROR, L"negative shift count" );

			if ( !big_fits ( y, count ) || ( mark == op::SHIFT_LEFT && count > 64000000 ) ) {

				if ( mark == op::SHIFT_RIGHT ) {

					out = value::integer ( x.negative ? -1 : 0 );

					return true;

				}

				return raise_text ( W_OVERFLOW_ERROR, L"shift count too large" );

			}

			if ( mark == op::SHIFT_LEFT )
				big_shift_left ( result, x, count );
			else
				big_shift_right ( result, x, count );

			break;

		}

		case op::AMPERSAND:
			big_bitwise ( result, x, y, 0 );
			break;

		case op::PIPE:
			big_bitwise ( result, x, y, 1 );
			break;

		case op::CARET:
			big_bitwise ( result, x, y, 2 );
			break;

		default:
			return type_error ( L"unsupported operand type(s) for ", operator_text ( mark ), L": 'int' and 'int'" );

	}

	out = big_value ( result );

	return true;

}

bool python::interpreter::arithmetic ( op mark, const value& a, const value& b, value& out, bool& handled ) {

	handled = false;

	if ( !is_number ( a ) || !is_number ( b ) )
		return true;

	handled = true;

	if ( a.tag == kind::FLOAT || b.tag == kind::FLOAT ) {

		if ( mark == op::AMPERSAND || mark == op::PIPE || mark == op::CARET || mark == op::SHIFT_LEFT || mark == op::SHIFT_RIGHT || mark == op::AT )
			return operand_error ( mark, a, b, false );

		double x = 0.0;
		double y = 0.0;

		if ( !to_float ( a, x ) || !to_float ( b, y ) )
			return false;

		return float_arithmetic ( mark, x, y, out );

	}

	if ( a.tag == kind::BOOL && b.tag == kind::BOOL && ( mark == op::AMPERSAND || mark == op::PIPE || mark == op::CARET ) ) {

		int64_t x = a.number;
		int64_t y = b.number;

		out = value::boolean ( mark == op::AMPERSAND ? ( x & y ) != 0 : ( mark == op::PIPE ? ( x | y ) != 0 : ( x ^ y ) != 0 ) );

		return true;

	}

	if ( a.tag == kind::OBJECT || b.tag == kind::OBJECT )
		return big_arithmetic ( mark, a, b, out );

	int64_t x = a.number;
	int64_t y = b.number;
	int64_t result = 0;

	switch ( mark ) {

		case op::PLUS:

			if ( __builtin_add_overflow ( x, y, &result ) )
				return big_arithmetic ( mark, a, b, out );

			out = value::integer ( result );

			return true;

		case op::MINUS:

			if ( __builtin_sub_overflow ( x, y, &result ) )
				return big_arithmetic ( mark, a, b, out );

			out = value::integer ( result );

			return true;

		case op::STAR:

			if ( __builtin_mul_overflow ( x, y, &result ) )
				return big_arithmetic ( mark, a, b, out );

			out = value::integer ( result );

			return true;

		case op::SLASH: {

			if ( y == 0 )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			int64_t limit = 1ll << 53;

			if ( x > -limit && x < limit && y > -limit && y < limit ) {

				out = value::real ( static_cast < double > ( x ) / static_cast < double > ( y ) );

				return true;

			}

			return big_arithmetic ( mark, a, b, out );

		}

		case op::DOUBLE_SLASH:
		case op::PERCENT: {

			if ( y == 0 )
				return raise_text ( W_ZERO_DIVISION_ERROR, L"division by zero" );

			if ( y == -1 ) {

				if ( mark == op::PERCENT ) {

					out = value::integer ( 0 );

					return true;

				}

				if ( x == static_cast < int64_t > ( 0x8000000000000000ull ) )
					return big_arithmetic ( mark, a, b, out );

				out = value::integer ( -x );

				return true;

			}

			int64_t quotient = x / y;
			int64_t remainder = x % y;

			if ( remainder != 0 && ( ( remainder < 0 ) != ( y < 0 ) ) ) {

				quotient--;
				remainder += y;

			}

			out = value::integer ( mark == op::PERCENT ? remainder : quotient );

			return true;

		}

		case op::DOUBLE_STAR: {

			if ( y < 0 ) {

				if ( x == 0 )
					return raise_text ( W_ZERO_DIVISION_ERROR, L"zero to a negative power" );

				return float_arithmetic ( mark, static_cast < double > ( x ), static_cast < double > ( y ), out );

			}

			int64_t product = 1;
			int64_t square = x;
			int64_t count = y;
			bool overflow = false;

			while ( count && !overflow ) {

				if ( count & 1 )
					overflow = __builtin_mul_overflow ( product, square, &product );

				count >>= 1;

				if ( count && !overflow )
					overflow = __builtin_mul_overflow ( square, square, &square );

			}

			if ( overflow )
				return big_arithmetic ( mark, a, b, out );

			out = value::integer ( product );

			return true;

		}

		case op::SHIFT_LEFT: {

			if ( y < 0 )
				return raise_text ( W_VALUE_ERROR, L"negative shift count" );

			if ( y < 63 ) {

				int64_t shifted = static_cast < int64_t > ( static_cast < uint64_t > ( x ) << y );

				if ( ( shifted >> y ) == x ) {

					out = value::integer ( shifted );

					return true;

				}

			}

			if ( x == 0 ) {

				out = value::integer ( 0 );

				return true;

			}

			return big_arithmetic ( mark, a, b, out );

		}

		case op::SHIFT_RIGHT:

			if ( y < 0 )
				return raise_text ( W_VALUE_ERROR, L"negative shift count" );

			out = value::integer ( y >= 64 ? ( x < 0 ? -1 : 0 ) : x >> y );

			return true;

		case op::AMPERSAND:
			out = value::integer ( x & y );
			return true;

		case op::PIPE:
			out = value::integer ( x | y );
			return true;

		case op::CARET:
			out = value::integer ( x ^ y );
			return true;

		default:
			return type_error ( L"unsupported operand type(s) for ", operator_text ( mark ), L": 'int' and 'int'" );

	}

}

bool python::interpreter::binary ( op mark, const value& a, const value& b, value& out ) {

	if ( a.tag == kind::INT && b.tag == kind::INT ) {

		int64_t result = 0;

		if ( mark == op::PLUS && !__builtin_add_overflow ( a.number, b.number, &result ) ) {

			out = value::integer ( result );

			return true;

		}

		if ( mark == op::MINUS && !__builtin_sub_overflow ( a.number, b.number, &result ) ) {

			out = value::integer ( result );

			return true;

		}

	}

	bool handled = false;

	if ( !arithmetic ( mark, a, b, out, handled ) )
		return false;

	if ( handled )
		return true;

	if ( a.is ( shape::INSTANCE ) || b.is ( shape::INSTANCE ) ) {

		bool found = false;

		if ( a.is ( shape::INSTANCE ) ) {

			if ( !dunder_one ( a, dunder_for ( mark ), b, out, found ) )
				return false;

			if ( found )
				return true;

		}

		if ( b.is ( shape::INSTANCE ) && reflected_for ( mark ) >= 0 && mark != op::LESS && mark != op::GREATER ) {

			if ( !dunder_one ( b, reflected_for ( mark ), a, out, found ) )
				return false;

			if ( found )
				return true;

		}

	}

	if ( a.is ( shape::STR ) ) {

		if ( mark == op::PLUS && b.is ( shape::STR ) ) {

			const str_object* x = as_str ( a );
			const str_object* y = as_str ( b );
			str_object* made = create < str_object > ( memory, shape::STR );

			made->chars.resize ( static_cast < size_t > ( x->size ( ) + y->size ( ) + 1 ) );

			if ( x->size ( ) )
				__builtin_memcpy ( made->chars.data ( ), x->text ( ), static_cast < size_t > ( x->size ( ) ) * sizeof ( wchar_t ) );

			if ( y->size ( ) )
				__builtin_memcpy ( made->chars.data ( ) + x->size ( ), y->text ( ), static_cast < size_t > ( y->size ( ) ) * sizeof ( wchar_t ) );

			made->chars [ static_cast < size_t > ( x->size ( ) + y->size ( ) ) ] = 0;
			out = value::adopt ( made );

			return true;

		}

		if ( mark == op::PERCENT )
			return percent_format ( a, b, out );

	}

	if ( mark == op::STAR && ( ( is_integer ( b ) && ( a.is ( shape::STR ) || a.is ( shape::LIST ) || a.is ( shape::TUPLE ) || a.is ( shape::BYTES ) ) ) || ( is_integer ( a ) && ( b.is ( shape::STR ) || b.is ( shape::LIST ) || b.is ( shape::TUPLE ) || b.is ( shape::BYTES ) ) ) ) ) {

		const value& sequence = is_integer ( b ) ? a : b;
		int64_t times = 0;

		if ( !index_of ( is_integer ( b ) ? b : a, times ) )
			return false;

		if ( times < 0 )
			times = 0;

		if ( sequence.is ( shape::STR ) ) {

			const str_object* x = as_str ( sequence );

			if ( static_cast < int64_t > ( x->size ( ) ) * times > 0x10000000ll )
				return raise_text ( W_OVERFLOW_ERROR, L"repeated string is too long" );

			base::list < wchar_t > text;

			text.reserve ( static_cast < size_t > ( x->size ( ) * times ) );

			for ( int64_t t = 0; t < times; t++ ) {

				for ( int32_t i = 0; i < x->size ( ); i++ )
					text.push ( x->chars [ static_cast < size_t > ( i ) ] );

			}

			out = text_value ( text );

			return true;

		}

		if ( sequence.is ( shape::BYTES ) ) {

			const bytes_object* x = as_bytes ( sequence );
			bytes_object* made = new_bytes ( memory );

			out = value::adopt ( made );

			for ( int64_t t = 0; t < times; t++ ) {

				for ( uint8_t byte : x->data )
					made->data.push ( byte );

			}

			return true;

		}

		const sequence_object* x = as_sequence ( sequence );

		if ( static_cast < int64_t > ( x->items.count ( ) ) * times > 0x8000000ll )
			return raise_text ( W_OVERFLOW_ERROR, L"repeated sequence is too long" );

		sequence_object* made = new_sequence ( memory, sequence.item->type );

		out = value::adopt ( made );
		made->items.reserve ( static_cast < size_t > ( x->items.count ( ) * times ) );

		for ( int64_t t = 0; t < times; t++ ) {

			for ( int32_t i = 0; i < x->items.count ( ); i++ )
				made->items.push ( x->items [ static_cast < size_t > ( i ) ] );

		}

		return true;

	}

	if ( mark == op::PLUS && ( ( a.is ( shape::LIST ) && b.is ( shape::LIST ) ) || ( a.is ( shape::TUPLE ) && b.is ( shape::TUPLE ) ) ) ) {

		const sequence_object* x = as_sequence ( a );
		const sequence_object* y = as_sequence ( b );
		sequence_object* made = new_sequence ( memory, a.item->type );

		made->items.reserve ( x->items.size ( ) + y->items.size ( ) );

		for ( const value& item : x->items )
			made->items.push ( item );

		for ( const value& item : y->items )
			made->items.push ( item );

		out = value::adopt ( made );

		return true;

	}

	if ( mark == op::PLUS && a.is ( shape::BYTES ) && b.is ( shape::BYTES ) ) {

		bytes_object* made = new_bytes ( memory );

		for ( uint8_t byte : as_bytes ( a )->data )
			made->data.push ( byte );

		for ( uint8_t byte : as_bytes ( b )->data )
			made->data.push ( byte );

		out = value::adopt ( made );

		return true;

	}

	if ( a.is ( shape::SET ) && b.is ( shape::SET ) && ( mark == op::PIPE || mark == op::AMPERSAND || mark == op::MINUS || mark == op::CARET ) ) {

		const table& x = as_dict ( a )->map;
		const table& y = as_dict ( b )->map;
		dict_object* made = new_dict ( memory, shape::SET );

		out = value::adopt ( made );

		for ( const entry& item : x.entries ) {

			if ( item.key.empty ( ) )
				continue;

			bool found = false;

			if ( !table_has ( y, item.key, found ) )
				return false;

			bool keep = mark == op::PIPE || ( mark == op::AMPERSAND ? found : !found );

			if ( keep && !table_set ( made->map, item.key, value::none ( ) ) )
				return false;

		}

		if ( mark == op::PIPE || mark == op::CARET ) {

			for ( const entry& item : y.entries ) {

				if ( item.key.empty ( ) )
					continue;

				bool found = false;

				if ( !table_has ( x, item.key, found ) )
					return false;

				if ( ( mark == op::PIPE || !found ) && !table_set ( made->map, item.key, value::none ( ) ) )
					return false;

			}

		}

		return true;

	}

	if ( mark == op::PIPE && a.is ( shape::DICT ) && b.is ( shape::DICT ) ) {

		dict_object* made = new_dict ( memory, shape::DICT );

		out = value::adopt ( made );
		made->map = as_dict ( a )->map;

		for ( const entry& item : as_dict ( b )->map.entries ) {

			if ( !item.key.empty ( ) && !table_set ( made->map, item.key, item.item ) )
				return false;

		}

		return true;

	}

	bool sequence_left = a.is ( shape::STR ) || a.is ( shape::LIST ) || a.is ( shape::TUPLE ) || a.is ( shape::BYTES );
	bool sequence_right = b.is ( shape::STR ) || b.is ( shape::LIST ) || b.is ( shape::TUPLE ) || b.is ( shape::BYTES );

	if ( mark == op::STAR && ( sequence_left || sequence_right ) )
		return type_error ( L"can't multiply sequence by non-int of type '", type_name ( sequence_left ? b : a ), L"'" );

	return operand_error ( mark, a, b, false );

}

bool python::interpreter::inplace ( op mark, const value& a, const value& b, value& out ) {

	if ( a.is ( shape::LIST ) && mark == op::PLUS ) {

		base::list < value > items;

		if ( !materialize ( b, items ) )
			return false;

		sequence_object* target = as_sequence ( a );

		for ( value& item : items )
			target->items.push ( base::move ( item ) );

		out = a;

		return true;

	}

	if ( a.is ( shape::SET ) && ( mark == op::PIPE || mark == op::AMPERSAND || mark == op::MINUS || mark == op::CARET ) && b.is ( shape::SET ) ) {

		value made;

		if ( !binary ( mark, a, b, made ) )
			return false;

		as_dict ( a )->map = as_dict ( made )->map;
		out = a;

		return true;

	}

	if ( a.is ( shape::DICT ) && mark == op::PIPE && b.is ( shape::DICT ) ) {

		for ( const entry& item : as_dict ( b )->map.entries ) {

			if ( !item.key.empty ( ) && !table_set ( as_dict ( a )->map, item.key, item.item ) )
				return false;

		}

		out = a;

		return true;

	}

	return binary ( mark, a, b, out );

}

bool python::interpreter::unary ( op mark, const value& a, value& out ) {

	if ( a.tag == kind::INT || a.tag == kind::BOOL ) {

		int64_t x = a.number;

		if ( mark == op::PLUS ) {

			out = value::integer ( x );

			return true;

		}

		if ( mark == op::TILDE ) {

			out = value::integer ( ~x );

			return true;

		}

		if ( x != static_cast < int64_t > ( 0x8000000000000000ull ) ) {

			out = value::integer ( -x );

			return true;

		}

		big made;

		big_from_signed ( made, x );
		big_negate ( made );
		out = big_value ( made );

		return true;

	}

	if ( a.tag == kind::FLOAT ) {

		if ( mark == op::TILDE )
			return type_error ( L"bad operand type for unary ~: 'float'" );

		out = value::real ( mark == op::MINUS ? -a.decimal : a.decimal );

		return true;

	}

	if ( a.is ( shape::BIG ) ) {

		big made;

		to_big ( a, made );

		if ( mark == op::MINUS )
			big_negate ( made );
		else if ( mark == op::TILDE ) {

			big one;

			big_from_signed ( one, 1 );
			big_add ( made, made, one );
			big_negate ( made );

		}

		out = big_value ( made );

		return true;

	}

	if ( a.is ( shape::INSTANCE ) ) {

		bool found = false;
		arguments none;

		if ( !dunder ( a, mark == op::MINUS ? W_D_NEG : ( mark == op::PLUS ? W_D_POS : W_D_INVERT ), none, out, found ) )
			return false;

		if ( found )
			return true;

	}

	base::list < wchar_t > text;
	const wchar_t* parts [ 4 ] = { L"bad operand type for unary ", operator_text ( mark ), L": '", type_name ( a ) };

	for ( const wchar_t* part : parts ) {

		for ( int32_t i = 0; part [ i ]; i++ )
			text.push ( part [ i ] );

	}

	text.push ( L'\'' );
	text.push ( 0 );

	return type_error ( text.data ( ) );

}

bool python::interpreter::contains ( const value& container, const value& item, bool& out ) {

	out = false;

	if ( container.is ( shape::STR ) ) {

		if ( !item.is ( shape::STR ) )
			return type_error ( L"'in <string>' requires string as left operand, not ", type_name ( item ) );

		const str_object* hay = as_str ( container );
		const str_object* needle = as_str ( item );

		for ( int32_t i = 0; i + needle->size ( ) <= hay->size ( ); i++ ) {

			if ( __builtin_memcmp ( hay->text ( ) + i, needle->text ( ), static_cast < size_t > ( needle->size ( ) ) * sizeof ( wchar_t ) ) == 0 ) {

				out = true;

				return true;

			}

		}

		return true;

	}

	if ( container.is ( shape::BYTES ) ) {

		const bytes_object* hay = as_bytes ( container );

		if ( is_integer ( item ) ) {

			int64_t wanted = 0;

			if ( !index_of ( item, wanted ) )
				return false;

			for ( uint8_t byte : hay->data )
				out = out || byte == wanted;

			return true;

		}

		if ( !item.is ( shape::BYTES ) )
			return type_error ( L"a bytes-like object is required" );

		const bytes_object* needle = as_bytes ( item );

		for ( int32_t i = 0; i + needle->data.count ( ) <= hay->data.count ( ) && !out; i++ )
			out = needle->data.empty ( ) || __builtin_memcmp ( hay->data.data ( ) + i, needle->data.data ( ), needle->data.size ( ) ) == 0;

		return true;

	}

	if ( container.is ( shape::LIST ) || container.is ( shape::TUPLE ) ) {

		const sequence_object* items = as_sequence ( container );

		for ( int32_t i = 0; i < items->items.count ( ); i++ ) {

			value candidate = items->items [ static_cast < size_t > ( i ) ];

			if ( !equal ( candidate, item, out ) )
				return false;

			if ( out )
				return true;

		}

		return true;

	}

	if ( container.is ( shape::DICT ) || container.is ( shape::SET ) )
		return table_has ( as_dict ( container )->map, item, out );

	if ( container.is ( shape::RANGE ) ) {

		const range_object* r = static_cast < const range_object* > ( container.item );

		if ( item.tag != kind::INT && item.tag != kind::BOOL )
			return true;

		int64_t x = item.number;
		bool inside = r->step > 0 ? ( x >= r->start && x < r->stop ) : ( x <= r->start && x > r->stop );

		out = inside && ( x - r->start ) % r->step == 0;

		return true;

	}

	if ( container.is ( shape::INSTANCE ) ) {

		value result;
		bool found = false;

		if ( !dunder_one ( container, W_D_CONTAINS, item, result, found ) )
			return false;

		if ( found )
			return truthy ( result, out );

	}

	value iterator;

	if ( !iterate ( container, iterator ) )
		return false;

	for ( ;; ) {

		value candidate;
		int32_t got = step ( iterator, candidate );

		if ( got < 0 )
			return false;

		if ( got == 0 )
			return true;

		if ( !equal ( candidate, item, out ) )
			return false;

		if ( out )
			return true;

	}

}

bool python::interpreter::hash_of ( const value& item, uint64_t& out ) {

	switch ( item.tag ) {

		case kind::NONE:
		case kind::EMPTY:
			out = 0x5A5A5A5Aull;
			return true;

		case kind::BOOL:
		case kind::INT:
			out = static_cast < uint64_t > ( item.number ) * 0x9E3779B97F4A7C15ull;
			return true;

		case kind::FLOAT: {

			double x = item.decimal;

			if ( float_finite ( x ) && float_trunc ( x ) == x ) {

				if ( x > -9.2e18 && x < 9.2e18 ) {

					out = static_cast < uint64_t > ( static_cast < int64_t > ( x ) ) * 0x9E3779B97F4A7C15ull;

					return true;

				}

				big made;

				big_from_double ( made, x );
				out = big_hash ( made );

				return true;

			}

			out = __builtin_bit_cast ( uint64_t, x ) * 0xC2B2AE3D27D4EB4Full;

			return true;

		}

		default:
			break;

	}

	switch ( item.item->type ) {

		case shape::BIG:
			out = big_hash ( as_big ( item )->number );
			return true;

		case shape::STR: {

			str_object* text = as_str ( item );

			if ( !text->hashed ) {

				text->hash = text_hash ( text->text ( ), text->size ( ) );
				text->hashed = true;

			}

			out = text->hash;

			return true;

		}

		case shape::BYTES: {

			uint64_t hash = 0xCBF29CE484222325ull;

			for ( uint8_t byte : as_bytes ( item )->data )
				hash = ( hash ^ byte ) * 0x100000001B3ull;

			out = hash ^ 0x77ull;

			return true;

		}

		case shape::TUPLE: {

			uint64_t hash = 0x345678ull;

			for ( int32_t i = 0; i < as_sequence ( item )->items.count ( ); i++ ) {

				uint64_t part = 0;
				value element = as_sequence ( item )->items [ static_cast < size_t > ( i ) ];

				if ( !hash_of ( element, part ) )
					return false;

				hash = ( hash ^ part ) * 0x100000001B3ull + static_cast < uint64_t > ( i );

			}

			out = hash;

			return true;

		}

		case shape::LIST:
		case shape::DICT:
		case shape::SET:
			return type_error ( L"unhashable type: '", type_name ( item ), L"'" );

		case shape::INSTANCE: {

			value result;
			bool found = false;
			arguments none;

			if ( !dunder ( item, W_D_HASH, none, result, found ) )
				return false;

			if ( found ) {

				if ( result.tag == kind::NONE )
					return type_error ( L"unhashable type: '", type_name ( item ), L"'" );

				return hash_of ( result, out );

			}

			out = reinterpret_cast < uint64_t > ( item.item ) >> 4;

			return true;

		}

		default:
			out = reinterpret_cast < uint64_t > ( item.item ) >> 4;
			return true;

	}

}

bool python::interpreter::iterate ( const value& source, value& out ) {

	if ( source.tag == kind::OBJECT ) {

		shape type = source.item->type;

		if ( type == shape::ITERATOR || type == shape::GENERATOR ) {

			out = source;

			return true;

		}

		iterator_object* made = nullptr;

		switch ( type ) {

			case shape::LIST:
			case shape::TUPLE:
				made = create < iterator_object > ( memory, shape::ITERATOR );
				made->mode = walk::SEQUENCE;
				break;

			case shape::STR:
				made = create < iterator_object > ( memory, shape::ITERATOR );
				made->mode = walk::TEXT;
				break;

			case shape::BYTES:
				made = create < iterator_object > ( memory, shape::ITERATOR );
				made->mode = walk::BYTES;
				break;

			case shape::DICT:
			case shape::SET:
				made = create < iterator_object > ( memory, shape::ITERATOR );
				made->mode = walk::TABLE_KEYS;
				break;

			case shape::RANGE: {

				const range_object* r = static_cast < const range_object* > ( source.item );

				made = create < iterator_object > ( memory, shape::ITERATOR );
				made->mode = walk::RANGE;
				made->index = r->start;
				made->stop = r->stop;
				made->step = r->step;

				break;

			}

			case shape::INSTANCE: {

				bool found = false;
				arguments none;

				if ( !dunder ( source, W_D_ITER, none, out, found ) )
					return false;

				if ( found )
					return true;

				value probe;

				if ( lookup_word ( as_instance ( source )->owner, W_D_NEXT, probe ) ) {

					out = source;

					return true;

				}

				break;

			}

			default:
				break;

		}

		if ( made ) {

			made->source = source;
			out = value::adopt ( made );

			return true;

		}

	}

	return type_error ( L"'", type_name ( source ), L"' object is not iterable" );

}

int32_t python::interpreter::step ( const value& iterator, value& item ) {

	if ( iterator.is ( shape::GENERATOR ) )
		return resume ( static_cast < generator_object* > ( iterator.item ), value::none ( ), item );

	if ( iterator.is ( shape::INSTANCE ) ) {

		bool found = false;
		arguments none;

		if ( !dunder ( iterator, W_D_NEXT, none, item, found ) ) {

			if ( raised_is ( W_STOP_ITERATION ) ) {

				raised.clear ( );
				raised_line = 0;

				return 0;

			}

			return -1;

		}

		if ( !found ) {

			type_error ( L"'", type_name ( iterator ), L"' object is not an iterator" );

			return -1;

		}

		return 1;

	}

	if ( !iterator.is ( shape::ITERATOR ) ) {

		type_error ( L"'", type_name ( iterator ), L"' object is not an iterator" );

		return -1;

	}

	iterator_object* at = static_cast < iterator_object* > ( iterator.item );

	switch ( at->mode ) {

		case walk::SEQUENCE: {

			const sequence_object* items = as_sequence ( at->source );

			if ( at->index >= items->items.count ( ) )
				return 0;

			item = items->items [ static_cast < size_t > ( at->index++ ) ];

			return 1;

		}

		case walk::TEXT: {

			const str_object* text = as_str ( at->source );

			if ( at->index >= text->size ( ) )
				return 0;

			item = make_str ( text->text ( ) + at->index, 1 );
			at->index++;

			return 1;

		}

		case walk::BYTES: {

			const bytes_object* data = as_bytes ( at->source );

			if ( at->index >= data->data.count ( ) )
				return 0;

			item = value::integer ( data->data [ static_cast < size_t > ( at->index++ ) ] );

			return 1;

		}

		case walk::RANGE: {

			if ( at->step > 0 ? at->index >= at->stop : at->index <= at->stop )
				return 0;

			item = value::integer ( at->index );

			if ( __builtin_add_overflow ( at->index, at->step, &at->index ) )
				at->index = at->stop;

			return 1;

		}

		case walk::TABLE_KEYS: {

			const table& map = as_dict ( at->source )->map;

			while ( at->index < map.entries.count ( ) && map.entries [ static_cast < size_t > ( at->index ) ].key.empty ( ) )
				at->index++;

			if ( at->index >= map.entries.count ( ) )
				return 0;

			item = map.entries [ static_cast < size_t > ( at->index++ ) ].key;

			return 1;

		}

		case walk::ENUMERATE: {

			value inner;
			value source = at->parts [ 0 ];
			int32_t got = step ( source, inner );

			if ( got <= 0 )
				return got;

			sequence_object* pair = new_sequence ( memory, shape::TUPLE );

			pair->items.push ( value::integer ( at->index++ ) );
			pair->items.push ( base::move ( inner ) );
			item = value::adopt ( pair );

			return 1;

		}

		case walk::ZIP: {

			if ( at->parts.empty ( ) )
				return 0;

			sequence_object* group = new_sequence ( memory, shape::TUPLE );
			value held = value::adopt ( group );

			for ( int32_t i = 0; i < at->parts.count ( ); i++ ) {

				value inner;
				value source = at->parts [ static_cast < size_t > ( i ) ];
				int32_t got = step ( source, inner );

				if ( got <= 0 )
					return got;

				group->items.push ( base::move ( inner ) );

			}

			item = held;

			return 1;

		}

		case walk::MAP: {

			base::list < value > given;

			for ( int32_t i = 0; i < at->parts.count ( ); i++ ) {

				value inner;
				value source = at->parts [ static_cast < size_t > ( i ) ];
				int32_t got = step ( source, inner );

				if ( got <= 0 )
					return got;

				given.push ( base::move ( inner ) );

			}

			arguments call;
			value function = at->function;

			call.items = given.data ( );
			call.count = given.count ( );

			return call_value ( function, call, item ) ? 1 : -1;

		}

		case walk::FILTER: {

			for ( ;; ) {

				value inner;
				value source = at->parts [ 0 ];
				int32_t got = step ( source, inner );

				if ( got <= 0 )
					return got;

				bool keep = false;

				if ( at->function.none_value ( ) ) {

					if ( !truthy ( inner, keep ) )
						return -1;

				} else {

					value verdict;
					arguments call;
					value function = at->function;

					call.items = &inner;
					call.count = 1;

					if ( !call_value ( function, call, verdict ) || !truthy ( verdict, keep ) )
						return -1;

				}

				if ( keep ) {

					item = base::move ( inner );

					return 1;

				}

			}

		}

		case walk::REVERSED: {

			if ( at->index < 0 )
				return 0;

			const sequence_object* items = as_sequence ( at->source );

			if ( at->index >= items->items.count ( ) ) {

				at->index = -1;

				return 0;

			}

			item = items->items [ static_cast < size_t > ( at->index-- ) ];

			return 1;

		}

	}

	return 0;

}

bool python::interpreter::materialize ( const value& source, base::list < value >& out ) {

	if ( source.is ( shape::LIST ) || source.is ( shape::TUPLE ) ) {

		base::list < value > items = as_sequence ( source )->items;

		out.reserve ( out.size ( ) + items.size ( ) );

		for ( value& item : items )
			out.push ( base::move ( item ) );

		return true;

	}

	value iterator;

	if ( !iterate ( source, iterator ) )
		return false;

	for ( ;; ) {

		value item;
		int32_t got = step ( iterator, item );

		if ( got < 0 )
			return false;

		if ( got == 0 )
			return true;

		out.push ( base::move ( item ) );

	}

}

bool python::interpreter::slice_bounds ( const value& slice, int64_t length, int64_t& start, int64_t& stop, int64_t& stride, int64_t& count ) {

	const slice_object* s = static_cast < const slice_object* > ( slice.item );

	stride = 1;

	if ( !s->step.none_value ( ) && !s->step.empty ( ) ) {

		if ( s->step.is ( shape::BIG ) )
			stride = as_big ( s->step )->number.negative ? -0x7FFFFFFFFFFFFFFFll : 0x7FFFFFFFFFFFFFFFll;
		else if ( !index_of ( s->step, stride ) )
			return false;

		if ( stride == 0 )
			return raise_text ( W_VALUE_ERROR, L"slice step cannot be zero" );

	}

	auto bound = [ & ] ( const value& given, int64_t fallback, int64_t& out ) {

		if ( given.none_value ( ) || given.empty ( ) ) {

			out = fallback;

			return true;

		}

		if ( given.is ( shape::BIG ) )
			out = as_big ( given )->number.negative ? -0x7FFFFFFFFFFFFFFFll : 0x7FFFFFFFFFFFFFFFll;
		else if ( !index_of ( given, out ) )
			return false;

		if ( out < 0 ) {

			out += length;

			if ( out < 0 )
				out = stride < 0 ? -1 : 0;

		} else if ( out >= length )
			out = stride < 0 ? length - 1 : length;

		return true;

	};

	if ( !bound ( s->start, stride < 0 ? length - 1 : 0, start ) )
		return false;

	if ( !bound ( s->stop, stride < 0 ? -1 : length, stop ) )
		return false;

	count = range_length ( start, stop, stride );

	return true;

}

bool python::interpreter::get_item ( const value& self, const value& key, value& out ) {

	if ( self.tag != kind::OBJECT )
		return type_error ( L"'", type_name ( self ), L"' object is not subscriptable" );

	switch ( self.item->type ) {

		case shape::LIST:
		case shape::TUPLE: {

			const sequence_object* items = as_sequence ( self );

			if ( key.is ( shape::SLICE ) ) {

				int64_t start = 0;
				int64_t stop = 0;
				int64_t stride = 0;
				int64_t count = 0;

				if ( !slice_bounds ( key, items->items.count ( ), start, stop, stride, count ) )
					return false;

				sequence_object* made = new_sequence ( memory, self.item->type );

				made->items.reserve ( static_cast < size_t > ( count ) );

				for ( int64_t i = 0, at = start; i < count; i++, at += stride )
					made->items.push ( items->items [ static_cast < size_t > ( at ) ] );

				out = value::adopt ( made );

				return true;

			}

			int64_t index = 0;

			if ( !sequence_index ( key, items->items.count ( ), index ) )
				return false;

			if ( index < 0 || index >= items->items.count ( ) )
				return raise_text ( W_INDEX_ERROR, self.item->type == shape::LIST ? L"list index out of range" : L"tuple index out of range" );

			out = items->items [ static_cast < size_t > ( index ) ];

			return true;

		}

		case shape::STR: {

			const str_object* text = as_str ( self );

			if ( key.is ( shape::SLICE ) ) {

				int64_t start = 0;
				int64_t stop = 0;
				int64_t stride = 0;
				int64_t count = 0;

				if ( !slice_bounds ( key, text->size ( ), start, stop, stride, count ) )
					return false;

				if ( stride == 1 ) {

					out = make_str ( text->text ( ) + start, static_cast < int32_t > ( count ) );

					return true;

				}

				base::list < wchar_t > chars;

				for ( int64_t i = 0, at = start; i < count; i++, at += stride )
					chars.push ( text->chars [ static_cast < size_t > ( at ) ] );

				out = text_value ( chars );

				return true;

			}

			int64_t index = 0;

			if ( !sequence_index ( key, text->size ( ), index ) )
				return false;

			if ( index < 0 || index >= text->size ( ) )
				return raise_text ( W_INDEX_ERROR, L"string index out of range" );

			out = make_str ( text->text ( ) + index, 1 );

			return true;

		}

		case shape::BYTES: {

			const bytes_object* data = as_bytes ( self );

			if ( key.is ( shape::SLICE ) ) {

				int64_t start = 0;
				int64_t stop = 0;
				int64_t stride = 0;
				int64_t count = 0;

				if ( !slice_bounds ( key, data->data.count ( ), start, stop, stride, count ) )
					return false;

				bytes_object* made = new_bytes ( memory );

				for ( int64_t i = 0, at = start; i < count; i++, at += stride )
					made->data.push ( data->data [ static_cast < size_t > ( at ) ] );

				out = value::adopt ( made );

				return true;

			}

			int64_t index = 0;

			if ( !sequence_index ( key, data->data.count ( ), index ) )
				return false;

			if ( index < 0 || index >= data->data.count ( ) )
				return raise_text ( W_INDEX_ERROR, L"index out of range" );

			out = value::integer ( data->data [ static_cast < size_t > ( index ) ] );

			return true;

		}

		case shape::DICT: {

			bool found = false;

			if ( !table_get ( as_dict ( self )->map, key, out, found ) )
				return false;

			if ( found )
				return true;

			raised_line = 0;

			return raise_value ( new_exception ( W_KEY_ERROR, key ) );

		}

		case shape::RANGE: {

			const range_object* r = static_cast < const range_object* > ( self.item );
			int64_t length = range_length ( r->start, r->stop, r->step );

			if ( key.is ( shape::SLICE ) ) {

				int64_t start = 0;
				int64_t stop = 0;
				int64_t stride = 0;
				int64_t count = 0;

				if ( !slice_bounds ( key, length, start, stop, stride, count ) )
					return false;

				range_object* made = create < range_object > ( memory, shape::RANGE );

				made->start = r->start + start * r->step;
				made->step = r->step * stride;
				made->stop = made->start + count * made->step;
				out = value::adopt ( made );

				return true;

			}

			int64_t index = 0;

			if ( !sequence_index ( key, length, index ) )
				return false;

			if ( index < 0 || index >= length )
				return raise_text ( W_INDEX_ERROR, L"range object index out of range" );

			out = value::integer ( r->start + index * r->step );

			return true;

		}

		case shape::INSTANCE: {

			bool found = false;

			if ( !dunder_one ( self, W_D_GETITEM, key, out, found ) )
				return false;

			if ( found )
				return true;

			break;

		}

		default:
			break;

	}

	return type_error ( L"'", type_name ( self ), L"' object is not subscriptable" );

}

bool python::interpreter::set_item ( const value& self, const value& key, const value& item ) {

	if ( self.is ( shape::LIST ) ) {

		sequence_object* items = as_sequence ( self );

		if ( key.is ( shape::SLICE ) ) {

			int64_t start = 0;
			int64_t stop = 0;
			int64_t stride = 0;
			int64_t count = 0;
			base::list < value > given;

			if ( !slice_bounds ( key, items->items.count ( ), start, stop, stride, count ) || !materialize ( item, given ) )
				return false;

			if ( stride == 1 ) {

				if ( stop < start )
					stop = start;

				base::list < value > rebuilt;

				for ( int64_t i = 0; i < start; i++ )
					rebuilt.push ( items->items [ static_cast < size_t > ( i ) ] );

				for ( value& part : given )
					rebuilt.push ( part );

				for ( int64_t i = stop; i < items->items.count ( ); i++ )
					rebuilt.push ( items->items [ static_cast < size_t > ( i ) ] );

				items->items = base::move ( rebuilt );

				return true;

			}

			if ( given.count ( ) != count )
				return raise_text ( W_VALUE_ERROR, L"attempt to assign sequence of wrong size to extended slice" );

			for ( int64_t i = 0, at = start; i < count; i++, at += stride )
				items->items [ static_cast < size_t > ( at ) ] = given [ static_cast < size_t > ( i ) ];

			return true;

		}

		int64_t index = 0;

		if ( !sequence_index ( key, items->items.count ( ), index ) )
			return false;

		if ( index < 0 || index >= items->items.count ( ) )
			return raise_text ( W_INDEX_ERROR, L"list assignment index out of range" );

		items->items [ static_cast < size_t > ( index ) ] = item;

		return true;

	}

	if ( self.is ( shape::DICT ) )
		return table_set ( as_dict ( self )->map, key, item );

	if ( self.is ( shape::INSTANCE ) ) {

		value given [ 2 ] = { key, item };
		arguments call;
		value result;
		bool found = false;

		call.items = given;
		call.count = 2;

		if ( !dunder ( self, W_D_SETITEM, call, result, found ) )
			return false;

		if ( found )
			return true;

	}

	return type_error ( L"'", type_name ( self ), L"' object does not support item assignment" );

}

bool python::interpreter::delete_item ( const value& self, const value& key ) {

	if ( self.is ( shape::LIST ) ) {

		sequence_object* items = as_sequence ( self );

		if ( key.is ( shape::SLICE ) ) {

			int64_t start = 0;
			int64_t stop = 0;
			int64_t stride = 0;
			int64_t count = 0;

			if ( !slice_bounds ( key, items->items.count ( ), start, stop, stride, count ) )
				return false;

			base::list < bool > doomed;
			base::list < value > kept;

			doomed.fill ( items->items.size ( ), false );

			for ( int64_t i = 0, at = start; i < count; i++, at += stride )
				doomed [ static_cast < size_t > ( at ) ] = true;

			for ( int32_t i = 0; i < items->items.count ( ); i++ ) {

				if ( !doomed [ static_cast < size_t > ( i ) ] )
					kept.push ( items->items [ static_cast < size_t > ( i ) ] );

			}

			items->items = base::move ( kept );

			return true;

		}

		int64_t index = 0;

		if ( !sequence_index ( key, items->items.count ( ), index ) )
			return false;

		if ( index < 0 || index >= items->items.count ( ) )
			return raise_text ( W_INDEX_ERROR, L"list assignment index out of range" );

		items->items.remove_at ( static_cast < size_t > ( index ) );

		return true;

	}

	if ( self.is ( shape::DICT ) ) {

		bool found = false;
		value removed;

		if ( !table_remove ( as_dict ( self )->map, key, found, removed ) )
			return false;

		if ( !found ) {

			raised_line = 0;

			return raise_value ( new_exception ( W_KEY_ERROR, key ) );

		}

		return true;

	}

	if ( self.is ( shape::INSTANCE ) ) {

		value result;
		bool found = false;

		if ( !dunder_one ( self, W_D_DELITEM, key, result, found ) )
			return false;

		if ( found )
			return true;

	}

	return type_error ( L"'", type_name ( self ), L"' object does not support item deletion" );

}

bool python::interpreter::length_of ( const value& item, int64_t& out ) {

	if ( item.tag == kind::OBJECT ) {

		switch ( item.item->type ) {

			case shape::STR:
				out = as_str ( item )->size ( );
				return true;

			case shape::BYTES:
				out = as_bytes ( item )->data.count ( );
				return true;

			case shape::LIST:
			case shape::TUPLE:
				out = as_sequence ( item )->items.count ( );
				return true;

			case shape::DICT:
			case shape::SET:
				out = as_dict ( item )->map.live;
				return true;

			case shape::RANGE: {

				const range_object* r = static_cast < const range_object* > ( item.item );

				out = range_length ( r->start, r->stop, r->step );

				return true;

			}

			case shape::INSTANCE: {

				value result;
				bool found = false;
				arguments none;

				if ( !dunder ( item, W_D_LEN, none, result, found ) )
					return false;

				if ( found ) {

					if ( !index_of ( result, out ) )
						return false;

					if ( out < 0 )
						return raise_text ( W_VALUE_ERROR, L"__len__() should return >= 0" );

					return true;

				}

				break;

			}

			default:
				break;

		}

	}

	return type_error ( L"object of type '", type_name ( item ), L"' has no len()" );

}
