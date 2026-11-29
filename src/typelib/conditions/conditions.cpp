#include "typelib/conditions/conditions.h"
#include "typelib/macros/macros.h"
#include "typelib/numbers/numbers.h"

int32_t typelib::binary_level ( mark punct ) {

	switch ( punct ) {

		case mark::OR_OR: return 1;
		case mark::AND_AND: return 2;
		case mark::BAR: return 3;
		case mark::CARET: return 4;
		case mark::AMPERSAND: return 5;
		case mark::EQUAL:
		case mark::NOT_EQUAL: return 6;
		case mark::LESS:
		case mark::GREATER:
		case mark::LESS_EQUAL:
		case mark::GREATER_EQUAL: return 7;
		case mark::SHIFT_LEFT:
		case mark::SHIFT_RIGHT: return 8;
		case mark::PLUS:
		case mark::MINUS: return 9;
		case mark::STAR:
		case mark::SLASH:
		case mark::PERCENT: return 10;
		default: return 0;

	}

}

typelib::pp_value typelib::boolean_value ( bool value ) {

	pp_value out;

	out.value = value ? 1 : 0;

	return out;

}

typelib::pp_value typelib::apply_binary ( mark punct, pp_value left, pp_value right, bool& ok ) {

	pp_value out;
	bool wide = left.is_unsigned || right.is_unsigned;
	uint64_t a = static_cast < uint64_t > ( left.value );
	uint64_t b = static_cast < uint64_t > ( right.value );
	int64_t x = left.value;
	int64_t y = right.value;

	ok = true;
	out.is_unsigned = wide;

	switch ( punct ) {

		case mark::STAR:
			out.value = static_cast < int64_t > ( a * b );
			break;

		case mark::SLASH:

			if ( !b ) {

				ok = false;

				return out;

			}

			out.value = wide ? static_cast < int64_t > ( a / b ) : ( y == -1 ? static_cast < int64_t > ( 0 - a ) : x / y );
			break;

		case mark::PERCENT:

			if ( !b ) {

				ok = false;

				return out;

			}

			out.value = wide ? static_cast < int64_t > ( a % b ) : ( y == -1 ? 0 : x % y );
			break;

		case mark::PLUS:
			out.value = static_cast < int64_t > ( a + b );
			break;

		case mark::MINUS:
			out.value = static_cast < int64_t > ( a - b );
			break;

		case mark::SHIFT_LEFT:
			out.value = static_cast < int64_t > ( a << ( b & 63 ) );
			out.is_unsigned = left.is_unsigned;
			break;

		case mark::SHIFT_RIGHT:
			out.value = left.is_unsigned ? static_cast < int64_t > ( a >> ( b & 63 ) ) : x >> ( b & 63 );
			out.is_unsigned = left.is_unsigned;
			break;

		case mark::LESS:
			return boolean_value ( wide ? a < b : x < y );

		case mark::GREATER:
			return boolean_value ( wide ? a > b : x > y );

		case mark::LESS_EQUAL:
			return boolean_value ( wide ? a <= b : x <= y );

		case mark::GREATER_EQUAL:
			return boolean_value ( wide ? a >= b : x >= y );

		case mark::EQUAL:
			return boolean_value ( a == b );

		case mark::NOT_EQUAL:
			return boolean_value ( a != b );

		case mark::AMPERSAND:
			out.value = static_cast < int64_t > ( a & b );
			break;

		case mark::CARET:
			out.value = static_cast < int64_t > ( a ^ b );
			break;

		case mark::BAR:
			out.value = static_cast < int64_t > ( a | b );
			break;

		case mark::AND_AND:
			return boolean_value ( a && b );

		case mark::OR_OR:
			return boolean_value ( a || b );

		default:
			ok = false;
			break;

	}

	return out;

}

bool typelib::preprocessor::special_operand ( const base::list < token >& line, int32_t& at, base::list < token >& out ) {

	const token& item = line [ static_cast < size_t > ( at ) ];
	int32_t n = line.count ( );

	if ( item.kind != token_kind::NAME )
		return false;

	token value = item;

	value.kind = token_kind::NUMBER;

	if ( item.text == id_defined ) {

		uint32_t name = 0;
		int32_t k = at + 1;

		if ( k < n && is_punct ( line [ static_cast < size_t > ( k ) ], mark::OPEN_PAREN ) ) {

			if ( k + 2 < n && line [ static_cast < size_t > ( k + 1 ) ].kind == token_kind::NAME && is_punct ( line [ static_cast < size_t > ( k + 2 ) ], mark::CLOSE_PAREN ) ) {

				name = line [ static_cast < size_t > ( k + 1 ) ].text;
				at = k + 2;

			}

		} else if ( k < n && line [ static_cast < size_t > ( k ) ].kind == token_kind::NAME ) {

			name = line [ static_cast < size_t > ( k ) ].text;
			at = k;

		}

		if ( !name )
			complain ( item, "\"defined\" needs a macro name" );

		value.text = name && known_name ( name ) ? id_one : id_zero;
		out.push ( value );

		return true;

	}

	bool include_probe = item.text == id_has_include || item.text == id_has_include_next;

	if ( !include_probe && !zero_probe ( item.text ) )
		return false;

	if ( at + 1 >= n || !is_punct ( line [ static_cast < size_t > ( at + 1 ) ], mark::OPEN_PAREN ) )
		return false;

	int32_t depth = 0;
	int32_t close = n - 1;

	for ( int32_t k = at + 1; k < n; k++ ) {

		if ( is_punct ( line [ static_cast < size_t > ( k ) ], mark::OPEN_PAREN ) )
			depth++;
		else if ( is_punct ( line [ static_cast < size_t > ( k ) ], mark::CLOSE_PAREN ) && --depth == 0 ) {

			close = k;

			break;

		}

	}

	bool found = false;

	if ( include_probe ) {

		base::list < char > name;
		bool quoted = false;

		if ( include_name ( line, at + 2, name, quoted ) ) {

			base::list < wchar_t > path;
			int32_t search = -1;

			found = resolve_include ( name.data ( ), name.count ( ) - 1, quoted, item.text == id_has_include_next, path, search );

		}

	}

	value.text = found ? id_one : id_zero;
	out.push ( value );
	at = close;

	return true;

}

bool typelib::preprocessor::evaluate_condition ( const base::list < token >& line, int32_t from, const token& site ) {

	base::list < token > prepared;

	for ( int32_t i = from; i < line.count ( ); i++ ) {

		if ( special_operand ( line, i, prepared ) )
			continue;

		prepared.push ( line [ static_cast < size_t > ( i ) ] );

	}

	base::list < token > expanded;

	expand_list ( prepared, 0, prepared.count ( ), expanded );

	base::list < token > expression;

	for ( int32_t i = 0; i < expanded.count ( ); i++ ) {

		if ( special_operand ( expanded, i, expression ) )
			continue;

		token item = expanded [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PACK )
			continue;

		if ( item.kind == token_kind::NAME ) {

			item.kind = token_kind::NUMBER;
			item.text = item.text == id_true ? id_one : id_zero;

		}

		expression.push ( item );

	}

	if ( expression.empty ( ) ) {

		complain ( site, "#if with no expression" );

		return false;

	}

	int32_t at = 0;
	pp_value value;

	if ( !eval_comma ( expression, at, value, true, 0 ) || at != expression.count ( ) ) {

		complain ( site, "invalid expression in #if" );

		return false;

	}

	return value.value != 0;

}

bool typelib::preprocessor::eval_comma ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth ) {

	if ( !eval_ternary ( expr, at, out, live, depth + 1 ) )
		return false;

	while ( at < expr.count ( ) && is_punct ( expr [ static_cast < size_t > ( at ) ], mark::COMMA ) ) {

		at++;

		if ( !eval_ternary ( expr, at, out, live, depth + 1 ) )
			return false;

	}

	return true;

}

bool typelib::preprocessor::eval_ternary ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth ) {

	if ( depth > 400 )
		return false;

	if ( !eval_binary ( expr, at, out, 1, live, depth + 1 ) )
		return false;

	if ( at < expr.count ( ) && is_punct ( expr [ static_cast < size_t > ( at ) ], mark::QUESTION ) ) {

		at++;

		bool choice = out.value != 0;
		pp_value first;
		pp_value second;

		if ( !eval_comma ( expr, at, first, live && choice, depth + 1 ) )
			return false;

		if ( at >= expr.count ( ) || !is_punct ( expr [ static_cast < size_t > ( at ) ], mark::COLON ) )
			return false;

		at++;

		if ( !eval_ternary ( expr, at, second, live && !choice, depth + 1 ) )
			return false;

		out = choice ? first : second;
		out.is_unsigned = first.is_unsigned || second.is_unsigned;

	}

	return true;

}

bool typelib::preprocessor::eval_binary ( const base::list < token >& expr, int32_t& at, pp_value& out, int32_t level, bool live, int32_t depth ) {

	if ( depth > 400 )
		return false;

	if ( !eval_unary ( expr, at, out, live, depth + 1 ) )
		return false;

	while ( at < expr.count ( ) && expr [ static_cast < size_t > ( at ) ].kind == token_kind::PUNCT ) {

		mark op = expr [ static_cast < size_t > ( at ) ].punct;
		int32_t found = binary_level ( op );

		if ( !found || found < level )
			break;

		at++;

		bool right_live = live;

		if ( op == mark::AND_AND )
			right_live = live && out.value != 0;
		else if ( op == mark::OR_OR )
			right_live = live && out.value == 0;

		pp_value right;

		if ( !eval_binary ( expr, at, right, found + 1, right_live, depth + 1 ) )
			return false;

		bool ok = true;
		pp_value result = apply_binary ( op, out, right, ok );

		if ( !ok && right_live && live )
			return false;

		out = ok ? result : pp_value ( );

	}

	return true;

}

bool typelib::preprocessor::eval_unary ( const base::list < token >& expr, int32_t& at, pp_value& out, bool live, int32_t depth ) {

	if ( depth > 400 || at >= expr.count ( ) )
		return false;

	const token& item = expr [ static_cast < size_t > ( at ) ];

	if ( item.kind == token_kind::PUNCT ) {

		switch ( item.punct ) {

			case mark::PLUS:
				at++;
				return eval_unary ( expr, at, out, live, depth + 1 );

			case mark::MINUS:

				at++;

				if ( !eval_unary ( expr, at, out, live, depth + 1 ) )
					return false;

				out.value = static_cast < int64_t > ( 0 - static_cast < uint64_t > ( out.value ) );

				return true;

			case mark::TILDE:

				at++;

				if ( !eval_unary ( expr, at, out, live, depth + 1 ) )
					return false;

				out.value = ~out.value;

				return true;

			case mark::BANG:

				at++;

				if ( !eval_unary ( expr, at, out, live, depth + 1 ) )
					return false;

				out = boolean_value ( out.value == 0 );

				return true;

			case mark::OPEN_PAREN:

				at++;

				if ( !eval_comma ( expr, at, out, live, depth + 1 ) )
					return false;

				if ( at >= expr.count ( ) || !is_punct ( expr [ static_cast < size_t > ( at ) ], mark::CLOSE_PAREN ) )
					return false;

				at++;

				return true;

			default:
				return false;

		}

	}

	if ( item.kind == token_kind::NUMBER ) {

		literal_value number = parse_number ( names.text ( item.text ), names.length ( item.text ) );

		if ( !number.ok || number.floating )
			return false;

		out.value = static_cast < int64_t > ( number.value );
		out.is_unsigned = number.is_unsigned || number.value > 0x7FFFFFFFFFFFFFFFull;
		at++;

		return true;

	}

	if ( item.kind == token_kind::CHARACTER ) {

		literal_value number = parse_character ( names.text ( item.text ), names.length ( item.text ) );

		out.value = static_cast < int64_t > ( number.value );
		out.is_unsigned = false;
		at++;

		return number.ok;

	}

	if ( item.kind == token_kind::NAME ) {

		out = pp_value ( );
		at++;

		return true;

	}

	return false;

}
