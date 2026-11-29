#include "python/builtins/builtins.h"
#include "python/dict/dict.h"
#include "python/floats/floats.h"
#include "python/format/format.h"
#include "python/operators/operators.h"
#include "base/sort/sort.h"
#include "base/utf8/utf8.h"

bool python::space_char ( wchar_t c ) {

	return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r' || c == 11 || c == 12 || c == 0xA0 || c == 0x2028 || c == 0x2029 || c == 0x3000;

}

bool python::trim_space ( const wchar_t*& text, int32_t& length ) {

	while ( length > 0 && space_char ( text [ 0 ] ) ) {

		text++;
		length--;

	}

	while ( length > 0 && space_char ( text [ length - 1 ] ) )
		length--;

	return length > 0;

}

const python::value* python::interpreter::keyword ( const arguments& given, int32_t name ) const {

	for ( int32_t i = 0; i < given.named_count; i++ ) {

		if ( given.names [ i ] == name )
			return &given.named [ i ];

	}

	return nullptr;

}

bool python::interpreter::no_keywords ( const arguments& given, const wchar_t* name ) {

	if ( given.named_count == 0 )
		return true;

	return type_error ( name, L"() takes no keyword arguments" );

}

bool python::interpreter::expect_count ( const arguments& given, int32_t low, int32_t high, const wchar_t* name ) {

	if ( given.count >= low && given.count <= high )
		return true;

	if ( low == high ) {

		base::list < wchar_t > text;

		append_integer ( text, low );
		append_text ( text, low == 1 ? L" argument" : L" arguments" );
		text.push ( 0 );

		return type_error ( name, L"() takes exactly ", text.data ( ) );

	}

	return type_error ( name, L"() got the wrong number of arguments" );

}

bool python::interpreter::write_output ( const base::list < wchar_t >& text ) {

	if ( current )
		current->print ( text.data ( ), text.count ( ) );

	return true;

}

bool python::interpreter::sort_items ( base::list < value >& items, const value& key, bool reverse ) {

	base::list < value > keys;
	int32_t count = items.count ( );

	if ( !key.empty ( ) && !key.none_value ( ) ) {

		keys.reserve ( static_cast < size_t > ( count ) );

		for ( int32_t i = 0; i < count; i++ ) {

			value result;
			arguments call;

			call.items = &items [ static_cast < size_t > ( i ) ];
			call.count = 1;

			if ( !call_value ( key, call, result ) )
				return false;

			keys.push ( base::move ( result ) );

		}

	} else
		keys = items;

	base::list < int32_t > order;

	order.reserve ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ )
		order.push ( i );

	bool failed = false;
	interpreter* self = this;

	base::sort ( order.data ( ), count, [ & ] ( int32_t a, int32_t b ) {

		if ( failed )
			return false;

		const value& x = keys [ static_cast < size_t > ( reverse ? b : a ) ];
		const value& y = keys [ static_cast < size_t > ( reverse ? a : b ) ];

		if ( x.tag == kind::INT && y.tag == kind::INT )
			return x.number < y.number;

		bool less = false;

		if ( !self->compare ( op::LESS, x, y, less ) ) {

			failed = true;

			return false;

		}

		return less;

	} );

	if ( failed )
		return false;

	base::list < value > sorted;

	sorted.reserve ( static_cast < size_t > ( count ) );

	for ( int32_t index : order )
		sorted.push ( items [ static_cast < size_t > ( index ) ] );

	items = base::move ( sorted );

	return true;

}

bool python::interpreter::extreme ( const arguments& given, bool maximum, value& out ) {

	const wchar_t* name = maximum ? L"max" : L"min";
	const value* key = keyword ( given, W_KEY );
	const value* fallback = keyword ( given, W_DEFAULT );
	base::list < value > items;

	if ( given.count == 0 )
		return type_error ( name, L"() expected at least 1 argument, got 0" );

	if ( given.count == 1 ) {

		if ( !materialize ( given.items [ 0 ], items ) )
			return false;

	} else {

		for ( int32_t i = 0; i < given.count; i++ )
			items.push ( given.items [ i ] );

	}

	if ( items.empty ( ) ) {

		if ( fallback ) {

			out = *fallback;

			return true;

		}

		return raise_text ( W_VALUE_ERROR, name, L"() iterable argument is empty" );

	}

	value best = items [ 0 ];
	value best_key = best;

	if ( key && !key->none_value ( ) ) {

		arguments call;

		call.items = &best;
		call.count = 1;

		if ( !call_value ( *key, call, best_key ) )
			return false;

	}

	for ( int32_t i = 1; i < items.count ( ); i++ ) {

		value candidate = items [ static_cast < size_t > ( i ) ];
		value candidate_key = candidate;

		if ( key && !key->none_value ( ) ) {

			arguments call;

			call.items = &candidate;
			call.count = 1;

			if ( !call_value ( *key, call, candidate_key ) )
				return false;

		}

		bool better = false;

		if ( !compare ( maximum ? op::GREATER : op::LESS, candidate_key, best_key, better ) )
			return false;

		if ( better ) {

			best = candidate;
			best_key = candidate_key;

		}

	}

	out = best;

	return true;

}

bool python::interpreter::update_pairs ( table& map, const base::list < value >& pairs ) {

	for ( int32_t i = 0; i < pairs.count ( ); i++ ) {

		base::list < value > parts;

		if ( !materialize ( pairs [ static_cast < size_t > ( i ) ], parts ) )
			return false;

		if ( parts.count ( ) != 2 ) {

			base::list < wchar_t > text;

			append_text ( text, L"dictionary update sequence element #" );
			append_integer ( text, i );
			append_text ( text, L" has length " );
			append_integer ( text, parts.count ( ) );
			append_text ( text, L"; 2 is required" );
			text.push ( 0 );

			return raise_text ( W_VALUE_ERROR, text.data ( ) );

		}

		if ( !table_set ( map, parts [ 0 ], parts [ 1 ] ) )
			return false;

	}

	return true;

}

bool python::interpreter::construct_native ( int32_t native, const arguments& given, value& out ) {

	if ( native != W_DICT && native != W_INT && native != W_STR && native != W_BYTES && !no_keywords ( given, code.name_text ( native ) ) )
		return false;

	switch ( native ) {

		case W_OBJECT: {

			instance_object* made = create < instance_object > ( memory, shape::INSTANCE );

			made->owner = natives [ W_OBJECT ];
			out = value::adopt ( made );

			return true;

		}

		case W_INT: {

			if ( given.count == 0 ) {

				out = value::integer ( 0 );

				return true;

			}

			const value* base_given = keyword ( given, code.intern ( L"base", -1 ) );

			if ( given.count > 2 )
				return type_error ( L"int() takes at most 2 arguments" );

			const value& item = given.items [ 0 ];
			int64_t radix = 10;

			if ( given.count == 2 && !index_of ( given.items [ 1 ], radix ) )
				return false;

			if ( base_given && !index_of ( *base_given, radix ) )
				return false;

			if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

				out = value::integer ( item.number );

				return true;

			}

			if ( item.is ( shape::BIG ) ) {

				out = item;

				return true;

			}

			if ( item.tag == kind::FLOAT ) {

				if ( float_nan ( item.decimal ) )
					return raise_text ( W_VALUE_ERROR, L"cannot convert float NaN to integer" );

				if ( !float_finite ( item.decimal ) )
					return raise_text ( W_OVERFLOW_ERROR, L"cannot convert float infinity to integer" );

				double whole = float_trunc ( item.decimal );

				if ( whole > -9.2e18 && whole < 9.2e18 ) {

					out = value::integer ( static_cast < int64_t > ( whole ) );

					return true;

				}

				big made;

				big_from_double ( made, whole );
				out = big_value ( made );

				return true;

			}

			if ( item.is ( shape::STR ) ) {

				const wchar_t* text = as_str ( item )->text ( );
				int32_t length = as_str ( item )->size ( );
				bool negative = false;

				trim_space ( text, length );

				if ( length > 0 && ( text [ 0 ] == L'+' || text [ 0 ] == L'-' ) ) {

					negative = text [ 0 ] == L'-';
					text++;
					length--;

				}

				if ( length >= 2 && text [ 0 ] == L'0' ) {

					wchar_t marker = text [ 1 ] | 0x20;
					int64_t implied = marker == L'x' ? 16 : ( marker == L'o' ? 8 : ( marker == L'b' ? 2 : 0 ) );

					if ( implied && ( radix == 0 || radix == implied ) ) {

						radix = implied;
						text += 2;
						length -= 2;

					}

				}

				if ( radix == 0 )
					radix = 10;

				big made;

				if ( radix < 2 || radix > 36 || length == 0 || text [ 0 ] == L'_' || text [ length - 1 ] == L'_' || !big_from_text ( made, text, length, static_cast < int32_t > ( radix ) ) ) {

					base::list < wchar_t > message;

					append_text ( message, L"invalid literal for int() with base " );
					append_integer ( message, radix );
					append_text ( message, L": " );
					quote_text ( as_str ( item ), message );
					message.push ( 0 );

					return raise_text ( W_VALUE_ERROR, message.data ( ) );

				}

				if ( negative )
					big_negate ( made );

				out = big_value ( made );

				return true;

			}

			if ( item.is ( shape::INSTANCE ) ) {

				bool found = false;
				arguments none;
				int32_t name = code.intern ( L"__int__", -1 );

				if ( !dunder ( item, name, none, out, found ) )
					return false;

				if ( found )
					return true;

			}

			return type_error ( L"int() argument must be a string or a number, not '", type_name ( item ), L"'" );

		}

		case W_FLOAT: {

			if ( given.count == 0 ) {

				out = value::real ( 0.0 );

				return true;

			}

			const value& item = given.items [ 0 ];

			if ( item.is ( shape::STR ) ) {

				const wchar_t* text = as_str ( item )->text ( );
				int32_t length = as_str ( item )->size ( );
				double parsed = 0.0;

				trim_space ( text, length );

				if ( !float_parse ( text, length, parsed ) ) {

					base::list < wchar_t > message;

					append_text ( message, L"could not convert string to float: " );
					quote_text ( as_str ( item ), message );
					message.push ( 0 );

					return raise_text ( W_VALUE_ERROR, message.data ( ) );

				}

				out = value::real ( parsed );

				return true;

			}

			double number = 0.0;

			if ( !to_float ( item, number ) )
				return false;

			out = value::real ( number );

			return true;

		}

		case W_STR: {

			if ( given.count == 0 ) {

				out = make_str ( L"", 0 );

				return true;

			}

			if ( given.items [ 0 ].is ( shape::BYTES ) && ( given.count > 1 || given.named_count > 0 ) )
				return call_native_method ( W_DECODE, given.items [ 0 ], arguments ( ), out );

			if ( given.items [ 0 ].is ( shape::STR ) ) {

				out = given.items [ 0 ];

				return true;

			}

			base::list < wchar_t > text;

			if ( !stringify ( given.items [ 0 ], text, false ) )
				return false;

			out = text_value ( text );

			return true;

		}

		case W_BOOL: {

			bool holds = false;

			if ( given.count && !truthy ( given.items [ 0 ], holds ) )
				return false;

			out = value::boolean ( holds );

			return true;

		}

		case W_BYTES: {

			bytes_object* made = new_bytes ( memory );
			value held = value::adopt ( made );

			if ( given.count == 0 ) {

				out = held;

				return true;

			}

			const value& item = given.items [ 0 ];

			if ( item.is ( shape::STR ) ) {

				arguments rest;

				rest.items = given.items + 1;
				rest.count = given.count - 1;
				rest.names = given.names;
				rest.named = given.named;
				rest.named_count = given.named_count;

				return call_native_method ( W_ENCODE, item, rest, out );

			}

			if ( item.tag == kind::INT ) {

				if ( item.number < 0 )
					return raise_text ( W_VALUE_ERROR, L"negative count" );

				made->data.fill ( static_cast < size_t > ( item.number ), 0 );
				out = held;

				return true;

			}

			if ( item.is ( shape::BYTES ) ) {

				made->data = as_bytes ( item )->data;
				out = held;

				return true;

			}

			base::list < value > items;

			if ( !materialize ( item, items ) )
				return false;

			for ( const value& part : items ) {

				int64_t byte = 0;

				if ( !index_of ( part, byte ) )
					return false;

				if ( byte < 0 || byte > 255 )
					return raise_text ( W_VALUE_ERROR, L"bytes must be in range(0, 256)" );

				made->data.push ( static_cast < uint8_t > ( byte ) );

			}

			out = held;

			return true;

		}

		case W_LIST:
		case W_TUPLE: {

			sequence_object* made = new_sequence ( memory, native == W_LIST ? shape::LIST : shape::TUPLE );
			value held = value::adopt ( made );

			if ( given.count > 1 )
				return type_error ( code.name_text ( native ), L"() takes at most 1 argument" );

			if ( given.count == 1 ) {

				if ( native == W_TUPLE && given.items [ 0 ].is ( shape::TUPLE ) ) {

					out = given.items [ 0 ];

					return true;

				}

				if ( !materialize ( given.items [ 0 ], made->items ) )
					return false;

			}

			out = held;

			return true;

		}

		case W_DICT: {

			dict_object* made = new_dict ( memory, shape::DICT );
			value held = value::adopt ( made );

			if ( given.count > 1 )
				return type_error ( L"dict expected at most 1 argument" );

			if ( given.count == 1 ) {

				const value& source = given.items [ 0 ];

				if ( source.is ( shape::DICT ) )
					made->map = as_dict ( source )->map;
				else {

					base::list < value > pairs;

					if ( !materialize ( source, pairs ) || !update_pairs ( made->map, pairs ) )
						return false;

				}

			}

			for ( int32_t i = 0; i < given.named_count; i++ ) {

				if ( !table_set ( made->map, code.names [ static_cast < size_t > ( given.names [ i ] ) ], given.named [ i ] ) )
					return false;

			}

			out = held;

			return true;

		}

		case W_SET: {

			dict_object* made = new_dict ( memory, shape::SET );
			value held = value::adopt ( made );

			if ( given.count > 1 )
				return type_error ( L"set expected at most 1 argument" );

			if ( given.count == 1 ) {

				base::list < value > items;

				if ( !materialize ( given.items [ 0 ], items ) )
					return false;

				for ( const value& item : items ) {

					if ( !table_set ( made->map, item, value::none ( ) ) )
						return false;

				}

			}

			out = held;

			return true;

		}

		case W_TYPE:

			if ( given.count != 1 )
				return type_error ( L"type() takes 1 argument" );

			out = class_of ( given.items [ 0 ] );

			return true;

		default:
			return type_error ( L"cannot create '", code.name_text ( native ), L"' instances" );

	}

}

bool python::interpreter::call_builtin ( const builtin_object* builtin, const arguments& given, value& out ) {

	if ( builtin->name == W_HOST_CALL )
		return call_host ( builtin, given, out );

	if ( builtin->self.is ( shape::MODULE ) )
		return call_math ( builtin, given, out );

	if ( builtin->name == W_SETTER ) {

		if ( given.count != 1 )
			return type_error ( L"setter() takes 1 argument" );

		const wrapper_object* old = static_cast < const wrapper_object* > ( builtin->self.item );
		wrapper_object* made = create < wrapper_object > ( memory, shape::WRAPPER );

		made->mode = wrap::PROPERTY;
		made->function = old->function;
		made->setter = given.items [ 0 ];
		out = value::adopt ( made );

		return true;

	}

	if ( !builtin->label.empty ( ) && ( builtin->name == W_D_INIT || builtin->name == W_D_STR || builtin->name == W_D_REPR ) ) {

		value self = builtin->self;

		if ( builtin->name == W_D_INIT ) {

			if ( self.is ( shape::INSTANCE ) && as_class ( as_instance ( self )->owner )->exception ) {

				sequence_object* args = new_sequence ( memory, shape::TUPLE );

				for ( int32_t i = 0; i < given.count; i++ )
					args->items.push ( given.items [ i ] );

				if ( !table_set ( as_instance ( self )->attributes, code.names [ W_ARGS ], value::adopt ( args ) ) )
					return false;

			}

			out = value::none ( );

			return true;

		}

		base::list < wchar_t > text;

		if ( self.is ( shape::INSTANCE ) && as_class ( as_instance ( self )->owner )->exception ) {

			const entry* args = find_text ( as_instance ( self )->attributes, as_str ( code.names [ W_ARGS ] ) );

			if ( args && args->item.is ( shape::TUPLE ) && as_sequence ( args->item )->items.count ( ) == 1 ) {

				if ( !stringify ( as_sequence ( args->item )->items [ 0 ], text, builtin->name == W_D_REPR ) )
					return false;

			} else if ( args && !stringify ( args->item, text, true ) )
				return false;

		} else {

			append_text ( text, L"<__main__." );
			append_text ( text, type_name ( self ) );
			append_text ( text, L" object>" );

		}

		out = text_value ( text );

		return true;

	}

	if ( !builtin->self.empty ( ) )
		return call_native_method ( builtin->name, builtin->self, given, out );

	return call_function_word ( builtin->name, given, out );

}

bool python::interpreter::call_function_word ( int32_t name, const arguments& given, value& out ) {

	const wchar_t* label = code.name_text ( name );

	switch ( name ) {

		case W_PRINT: {

			const value* sep = keyword ( given, W_SEP );
			const value* end = keyword ( given, W_END );
			base::list < wchar_t > text;

			for ( int32_t i = 0; i < given.count; i++ ) {

				if ( i ) {

					if ( sep && sep->is ( shape::STR ) )
						append_text ( text, as_str ( *sep )->text ( ), as_str ( *sep )->size ( ) );
					else if ( !sep || sep->none_value ( ) )
						text.push ( L' ' );
					else
						return type_error ( L"sep must be None or a string" );

				}

				if ( !stringify ( given.items [ i ], text, false ) )
					return false;

			}

			if ( end && end->is ( shape::STR ) )
				append_text ( text, as_str ( *end )->text ( ), as_str ( *end )->size ( ) );
			else if ( !end || end->none_value ( ) )
				text.push ( L'\n' );
			else
				return type_error ( L"end must be None or a string" );

			write_output ( text );
			out = value::none ( );

			return true;

		}

		case W_LEN: {

			int64_t size = 0;

			if ( !expect_count ( given, 1, 1, label ) || !length_of ( given.items [ 0 ], size ) )
				return false;

			out = value::integer ( size );

			return true;

		}

		case W_RANGE: {

			if ( !no_keywords ( given, label ) || !expect_count ( given, 1, 3, label ) )
				return false;

			int64_t parts [ 3 ] = { 0, 0, 1 };

			for ( int32_t i = 0; i < given.count; i++ ) {

				if ( given.items [ i ].is ( shape::BIG ) )
					return raise_text ( W_OVERFLOW_ERROR, L"range() arguments must fit in 64 bits" );

				if ( !index_of ( given.items [ i ], parts [ i ] ) )
					return false;

			}

			range_object* made = create < range_object > ( memory, shape::RANGE );

			out = value::adopt ( made );

			if ( given.count == 1 ) {

				made->stop = parts [ 0 ];

				return true;

			}

			made->start = parts [ 0 ];
			made->stop = parts [ 1 ];
			made->step = parts [ 2 ];

			if ( made->step == 0 )
				return raise_text ( W_VALUE_ERROR, L"range() arg 3 must not be zero" );

			return true;

		}

		case W_ENUMERATE: {

			const value* start = keyword ( given, W_START );

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			iterator_object* made = create < iterator_object > ( memory, shape::ITERATOR );
			value held = value::adopt ( made );
			value inner;

			made->mode = walk::ENUMERATE;

			if ( !iterate ( given.items [ 0 ], inner ) )
				return false;

			made->parts.push ( inner );

			const value* first = given.count == 2 ? &given.items [ 1 ] : start;

			if ( first && !index_of ( *first, made->index ) )
				return false;

			out = held;

			return true;

		}

		case W_ZIP:
		case W_MAP:
		case W_FILTER: {

			if ( !no_keywords ( given, label ) )
				return false;

			iterator_object* made = create < iterator_object > ( memory, shape::ITERATOR );
			value held = value::adopt ( made );
			int32_t first = 0;

			made->mode = name == W_ZIP ? walk::ZIP : ( name == W_MAP ? walk::MAP : walk::FILTER );

			if ( name != W_ZIP ) {

				if ( given.count < 2 || ( name == W_FILTER && given.count != 2 ) )
					return type_error ( label, L"() got the wrong number of arguments" );

				made->function = given.items [ 0 ];
				first = 1;

			}

			for ( int32_t i = first; i < given.count; i++ ) {

				value inner;

				if ( !iterate ( given.items [ i ], inner ) )
					return false;

				made->parts.push ( inner );

			}

			out = held;

			return true;

		}

		case W_SORTED: {

			const value* key = keyword ( given, W_KEY );
			const value* reverse = keyword ( given, W_REVERSE );
			bool backwards = false;

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			if ( reverse && !truthy ( *reverse, backwards ) )
				return false;

			sequence_object* made = new_sequence ( memory, shape::LIST );
			value held = value::adopt ( made );

			if ( !materialize ( given.items [ 0 ], made->items ) )
				return false;

			if ( given.items [ 0 ].is ( shape::LIST ) )
				made->items = as_sequence ( given.items [ 0 ] )->items;

			if ( !sort_items ( made->items, key ? *key : value ( ), backwards ) )
				return false;

			out = held;

			return true;

		}

		case W_REVERSED: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			const value& source = given.items [ 0 ];

			if ( source.is ( shape::RANGE ) ) {

				const range_object* r = static_cast < const range_object* > ( source.item );
				int64_t count = range_length ( r->start, r->stop, r->step );
				range_object* made = create < range_object > ( memory, shape::RANGE );
				value held = value::adopt ( made );

				made->start = r->start + ( count - 1 ) * r->step;
				made->stop = r->start - r->step;
				made->step = -r->step;

				return iterate ( held, out );

			}

			iterator_object* made = create < iterator_object > ( memory, shape::ITERATOR );
			value held = value::adopt ( made );

			made->mode = walk::REVERSED;

			if ( source.is ( shape::LIST ) || source.is ( shape::TUPLE ) )
				made->source = source;
			else {

				sequence_object* items = new_sequence ( memory, shape::LIST );

				made->source = value::adopt ( items );

				if ( !materialize ( source, items->items ) )
					return false;

			}

			made->index = as_sequence ( made->source )->items.count ( ) - 1;
			out = held;

			return true;

		}

		case W_MIN:
		case W_MAX:
			return extreme ( given, name == W_MAX, out );

		case W_SUM: {

			const value* start = keyword ( given, W_START );

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			value total = given.count == 2 ? given.items [ 1 ] : ( start ? *start : value::integer ( 0 ) );
			value iterator;

			if ( total.is ( shape::STR ) )
				return type_error ( L"sum() can't sum strings [use ''.join(seq) instead]" );

			if ( !iterate ( given.items [ 0 ], iterator ) )
				return false;

			bool compensated = false;
			volatile double running = 0.0;
			volatile double correction = 0.0;

			for ( ;; ) {

				value item;
				int32_t got = step ( iterator, item );

				if ( got < 0 )
					return false;

				if ( got == 0 )
					break;

				bool simple = item.tag == kind::FLOAT || item.tag == kind::INT || item.tag == kind::BOOL;

				if ( simple && ( compensated || total.tag == kind::FLOAT ) ) {

					if ( !compensated ) {

						running = total.decimal;
						correction = 0.0;
						compensated = true;

					}

					double x = item.tag == kind::FLOAT ? item.decimal : static_cast < double > ( item.number );
					double s = running;
					volatile double t = s + x;
					double magnitude_s = s < 0.0 ? -s : s;
					double magnitude_x = x < 0.0 ? -x : x;

					if ( magnitude_s >= magnitude_x ) {

						volatile double lost = s - t;

						correction = correction + ( lost + x );

					} else {

						volatile double lost = x - t;

						correction = correction + ( lost + s );

					}

					running = t;

					continue;

				}

				if ( compensated ) {

					total = value::real ( running + correction );
					compensated = false;

				}

				value next;

				if ( !binary ( op::PLUS, total, item, next ) )
					return false;

				total = base::move ( next );

			}

			if ( compensated )
				total = value::real ( float_finite ( running ) ? running + correction : running );

			out = total;

			return true;

		}

		case W_ABS: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			const value& item = given.items [ 0 ];

			if ( item.tag == kind::FLOAT ) {

				out = value::real ( item.decimal < 0.0 || float_negative ( item.decimal ) ? -item.decimal : item.decimal );

				return true;

			}

			if ( is_integer ( item ) ) {

				bool negative = item.is ( shape::BIG ) ? as_big ( item )->number.negative : item.number < 0;

				if ( !negative ) {

					out = item.tag == kind::BOOL ? value::integer ( item.number ) : item;

					return true;

				}

				return unary ( op::MINUS, item, out );

			}

			if ( item.is ( shape::INSTANCE ) ) {

				bool found = false;
				arguments none;

				if ( !dunder ( item, code.intern ( L"__abs__", -1 ), none, out, found ) )
					return false;

				if ( found )
					return true;

			}

			return type_error ( L"bad operand type for abs(): '", type_name ( item ), L"'" );

		}

		case W_HEX:
		case W_BIN:
		case W_OCT: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			if ( !is_integer ( given.items [ 0 ] ) )
				return type_error ( L"'", type_name ( given.items [ 0 ] ), L"' object cannot be interpreted as an integer" );

			big number;
			base::list < wchar_t > text;

			to_big ( given.items [ 0 ], number );

			if ( number.negative )
				text.push ( L'-' );

			number.negative = false;
			text.push ( L'0' );
			text.push ( name == W_HEX ? L'x' : ( name == W_BIN ? L'b' : L'o' ) );
			big_to_text ( number, name == W_HEX ? 16 : ( name == W_BIN ? 2 : 8 ), false, text );
			out = text_value ( text );

			return true;

		}

		case W_ORD: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			const value& item = given.items [ 0 ];

			if ( item.is ( shape::STR ) ) {

				const str_object* text = as_str ( item );

				if ( text->size ( ) == 2 && text->chars [ 0 ] >= 0xD800 && text->chars [ 0 ] < 0xDC00 ) {

					out = value::integer ( 0x10000 + ( ( text->chars [ 0 ] - 0xD800 ) << 10 ) + ( text->chars [ 1 ] - 0xDC00 ) );

					return true;

				}

				if ( text->size ( ) == 1 ) {

					out = value::integer ( text->chars [ 0 ] );

					return true;

				}

				return type_error ( L"ord() expected a character" );

			}

			if ( item.is ( shape::BYTES ) && as_bytes ( item )->data.count ( ) == 1 ) {

				out = value::integer ( as_bytes ( item )->data [ 0 ] );

				return true;

			}

			return type_error ( L"ord() expected string of length 1" );

		}

		case W_CHR: {

			int64_t code_point = 0;

			if ( !expect_count ( given, 1, 1, label ) || !index_of ( given.items [ 0 ], code_point ) )
				return false;

			if ( code_point < 0 || code_point > 0x10FFFF )
				return raise_text ( W_VALUE_ERROR, L"chr() arg not in range(0x110000)" );

			wchar_t pair [ 2 ];

			if ( code_point >= 0x10000 ) {

				code_point -= 0x10000;
				pair [ 0 ] = static_cast < wchar_t > ( 0xD800 + ( code_point >> 10 ) );
				pair [ 1 ] = static_cast < wchar_t > ( 0xDC00 + ( code_point & 0x3FF ) );
				out = make_str ( pair, 2 );

				return true;

			}

			pair [ 0 ] = static_cast < wchar_t > ( code_point );
			out = make_str ( pair, 1 );

			return true;

		}

		case W_ISINSTANCE:
		case W_ISSUBCLASS: {

			if ( !expect_count ( given, 2, 2, label ) )
				return false;

			const value& item = given.items [ 0 ];
			const value& wanted = given.items [ 1 ];
			bool holds = false;

			if ( name == W_ISSUBCLASS && !item.is ( shape::CLASS ) )
				return type_error ( L"issubclass() arg 1 must be a class" );

			if ( wanted.is ( shape::TUPLE ) ) {

				for ( const value& option : as_sequence ( wanted )->items ) {

					if ( !option.is ( shape::CLASS ) )
						return type_error ( label, L"() arg 2 must be a type or tuple of types" );

					holds = holds || ( name == W_ISINSTANCE ? is_instance ( item, option ) : is_subclass ( item, option ) );

				}

			} else if ( wanted.is ( shape::CLASS ) )
				holds = name == W_ISINSTANCE ? is_instance ( item, wanted ) : is_subclass ( item, wanted );
			else
				return type_error ( label, L"() arg 2 must be a type or tuple of types" );

			out = value::boolean ( holds );

			return true;

		}

		case W_GETATTR:
		case W_HASATTR:
		case W_SETATTR:
		case W_DELATTR: {

			int32_t low = name == W_SETATTR || ( name == W_GETATTR && given.count == 3 ) ? 3 : 2;

			if ( !expect_count ( given, 2, name == W_GETATTR || name == W_SETATTR ? 3 : 2, label ) )
				return false;

			if ( !given.items [ 1 ].is ( shape::STR ) )
				return type_error ( L"attribute name must be string" );

			int32_t attribute = code.intern_value ( given.items [ 1 ] );

			if ( name == W_SETATTR ) {

				if ( given.count != low )
					return type_error ( L"setattr expected 3 arguments" );

				out = value::none ( );

				return set_attribute ( given.items [ 0 ], attribute, given.items [ 2 ] );

			}

			if ( name == W_DELATTR ) {

				out = value::none ( );

				return delete_attribute ( given.items [ 0 ], attribute );

			}

			bool found = false;

			if ( !find_attribute ( given.items [ 0 ], attribute, out, found ) )
				return false;

			if ( name == W_HASATTR ) {

				out = value::boolean ( found );

				return true;

			}

			if ( found )
				return true;

			if ( given.count == 3 ) {

				out = given.items [ 2 ];

				return true;

			}

			return get_attribute ( given.items [ 0 ], attribute, out );

		}

		case W_ITER:

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			return iterate ( given.items [ 0 ], out );

		case W_NEXT: {

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			int32_t got = step ( given.items [ 0 ], out );

			if ( got < 0 )
				return false;

			if ( got == 0 ) {

				if ( given.count == 2 ) {

					out = given.items [ 1 ];

					return true;

				}

				raised_line = 0;

				return raise_value ( new_exception ( W_STOP_ITERATION, value ( ) ) );

			}

			return true;

		}

		case W_ANY:
		case W_ALL: {

			value iterator;

			if ( !expect_count ( given, 1, 1, label ) || !iterate ( given.items [ 0 ], iterator ) )
				return false;

			bool wanted = name == W_ANY;

			for ( ;; ) {

				value item;
				int32_t got = step ( iterator, item );

				if ( got < 0 )
					return false;

				if ( got == 0 )
					break;

				bool holds = false;

				if ( !truthy ( item, holds ) )
					return false;

				if ( holds == wanted ) {

					out = value::boolean ( wanted );

					return true;

				}

			}

			out = value::boolean ( !wanted );

			return true;

		}

		case W_ROUND: {

			const value* digits_given = keyword ( given, code.intern ( L"ndigits", -1 ) );

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			const value& item = given.items [ 0 ];
			const value* digits = given.count == 2 ? &given.items [ 1 ] : digits_given;
			bool has_digits = digits && !digits->none_value ( );
			int64_t places = 0;

			if ( has_digits && !index_of ( *digits, places ) )
				return false;

			if ( item.tag == kind::FLOAT ) {

				double x = item.decimal;

				if ( has_digits ) {

					out = value::real ( float_round ( x, static_cast < int32_t > ( places > 400 ? 400 : ( places < -400 ? -400 : places ) ) ) );

					return true;

				}

				if ( float_nan ( x ) )
					return raise_text ( W_VALUE_ERROR, L"cannot convert float NaN to integer" );

				if ( !float_finite ( x ) )
					return raise_text ( W_OVERFLOW_ERROR, L"cannot convert float infinity to integer" );

				double whole = float_floor ( x );
				double difference = x - whole;

				if ( difference > 0.5 || ( difference == 0.5 && float_fmod ( whole, 2.0 ) != 0.0 ) )
					whole += 1.0;

				if ( whole > -9.2e18 && whole < 9.2e18 ) {

					out = value::integer ( static_cast < int64_t > ( whole ) );

					return true;

				}

				big made;

				big_from_double ( made, whole );
				out = big_value ( made );

				return true;

			}

			if ( is_integer ( item ) ) {

				if ( !has_digits || places >= 0 ) {

					out = item.tag == kind::BOOL ? value::integer ( item.number ) : item;

					return true;

				}

				big number;
				big power;
				big quotient;
				big remainder;

				to_big ( item, number );
				big_power_of_ten ( power, static_cast < int32_t > ( -places > 400 ? 400 : -places ) );
				big_divide ( quotient, remainder, number, power );

				big twice;

				big_shift_left ( twice, remainder, 1 );

				int32_t order = big_compare ( twice, power );
				bool odd = !quotient.limbs.empty ( ) && ( quotient.limbs [ 0 ] & 1 );

				if ( order > 0 || ( order == 0 && odd ) ) {

					big one;

					big_from_signed ( one, 1 );
					big_add ( quotient, quotient, one );

				}

				big_multiply ( quotient, quotient, power );
				out = big_value ( quotient );

				return true;

			}

			if ( item.is ( shape::INSTANCE ) ) {

				bool found = false;
				int32_t dunder_name = code.intern ( L"__round__", -1 );
				arguments rest;

				rest.items = given.items + 1;
				rest.count = given.count - 1;

				if ( !dunder ( item, dunder_name, rest, out, found ) )
					return false;

				if ( found )
					return true;

			}

			return type_error ( L"type ", type_name ( item ), L" doesn't define __round__ method" );

		}

		case W_REPR: {

			base::list < wchar_t > text;

			if ( !expect_count ( given, 1, 1, label ) || !stringify ( given.items [ 0 ], text, true ) )
				return false;

			out = text_value ( text );

			return true;

		}

		case W_FORMAT: {

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			base::list < wchar_t > text;
			const wchar_t* spec = L"";
			int32_t length = 0;

			if ( given.count == 2 ) {

				if ( !given.items [ 1 ].is ( shape::STR ) )
					return type_error ( L"format() argument 2 must be str" );

				spec = as_str ( given.items [ 1 ] )->text ( );
				length = as_str ( given.items [ 1 ] )->size ( );

			}

			if ( !format_value ( given.items [ 0 ], spec, length, text ) )
				return false;

			out = text_value ( text );

			return true;

		}

		case W_DIVMOD: {

			if ( !expect_count ( given, 2, 2, label ) )
				return false;

			value quotient;
			value remainder;

			if ( !binary ( op::DOUBLE_SLASH, given.items [ 0 ], given.items [ 1 ], quotient ) || !binary ( op::PERCENT, given.items [ 0 ], given.items [ 1 ], remainder ) )
				return false;

			sequence_object* made = new_sequence ( memory, shape::TUPLE );

			made->items.push ( quotient );
			made->items.push ( remainder );
			out = value::adopt ( made );

			return true;

		}

		case W_POW: {

			if ( !expect_count ( given, 2, 3, label ) )
				return false;

			if ( given.count == 2 )
				return binary ( op::DOUBLE_STAR, given.items [ 0 ], given.items [ 1 ], out );

			if ( !is_integer ( given.items [ 0 ] ) || !is_integer ( given.items [ 1 ] ) || !is_integer ( given.items [ 2 ] ) )
				return type_error ( L"pow() 3rd argument not allowed unless all arguments are integers" );

			big base_number;
			big exponent;
			big modulus;
			big result;
			big scratch;

			to_big ( given.items [ 0 ], base_number );
			to_big ( given.items [ 1 ], exponent );
			to_big ( given.items [ 2 ], modulus );

			if ( big_zero ( modulus ) )
				return raise_text ( W_VALUE_ERROR, L"pow() 3rd argument cannot be 0" );

			if ( exponent.negative )
				return raise_text ( W_VALUE_ERROR, L"pow() negative exponent with modulus is not supported" );

			big_from_signed ( result, 1 );
			big_divide ( scratch, base_number, base_number, modulus );

			int64_t bits = big_bit_length ( exponent );

			for ( int64_t bit = 0; bit < bits; bit++ ) {

				if ( ( exponent.limbs [ static_cast < size_t > ( bit / 32 ) ] >> ( bit % 32 ) ) & 1 ) {

					big_multiply ( result, result, base_number );
					big_divide ( scratch, result, result, modulus );

				}

				big_multiply ( base_number, base_number, base_number );
				big_divide ( scratch, base_number, base_number, modulus );

			}

			big_divide ( scratch, result, result, modulus );
			out = big_value ( result );

			return true;

		}

		case W_HASH: {

			uint64_t hash = 0;

			if ( !expect_count ( given, 1, 1, label ) || !hash_of ( given.items [ 0 ], hash ) )
				return false;

			out = value::integer ( static_cast < int64_t > ( hash >> 1 ) );

			return true;

		}

		case W_ID: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			const value& item = given.items [ 0 ];

			out = value::integer ( item.tag == kind::OBJECT ? static_cast < int64_t > ( reinterpret_cast < uint64_t > ( item.item ) >> 1 ) : static_cast < int64_t > ( item.bits >> 1 ) );

			return true;

		}

		case W_CALLABLE: {

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			const value& item = given.items [ 0 ];
			bool holds = item.is ( shape::FUNCTION ) || item.is ( shape::BUILTIN ) || item.is ( shape::CLASS ) || item.is ( shape::METHOD );

			if ( item.is ( shape::INSTANCE ) ) {

				value probe;

				holds = lookup_word ( as_instance ( item )->owner, W_D_CALL, probe );

			}

			out = value::boolean ( holds );

			return true;

		}

		case W_SUPER: {

			value start;
			value self;

			if ( given.count == 2 ) {

				if ( !given.items [ 0 ].is ( shape::CLASS ) )
					return type_error ( L"super() argument 1 must be a type" );

				start = as_class ( given.items [ 0 ] )->base;
				self = given.items [ 1 ];

			} else if ( given.count == 0 ) {

				if ( !top || !top->function.is ( shape::FUNCTION ) )
					return raise_text ( W_RUNTIME_ERROR, L"super(): no arguments" );

				const function_object* function = static_cast < const function_object* > ( top->function.item );

				if ( !function->owner.is ( shape::CLASS ) )
					return raise_text ( W_RUNTIME_ERROR, L"super(): __class__ cell not found" );

				const scope_object* scope = static_cast < const scope_object* > ( top->scope.item );

				if ( !scope || scope->slots.empty ( ) || scope->slots [ 0 ].empty ( ) )
					return raise_text ( W_RUNTIME_ERROR, L"super(): no arguments" );

				start = as_class ( function->owner )->base;
				self = scope->slots [ 0 ];

			} else
				return type_error ( L"super() takes 0 or 2 arguments" );

			super_object* made = create < super_object > ( memory, shape::SUPER );

			made->start = start;
			made->self = self;
			out = value::adopt ( made );

			return true;

		}

		case W_STATICMETHOD:
		case W_CLASSMETHOD:
		case W_PROPERTY: {

			if ( !expect_count ( given, 1, name == W_PROPERTY ? 2 : 1, label ) )
				return false;

			wrapper_object* made = create < wrapper_object > ( memory, shape::WRAPPER );

			made->mode = name == W_STATICMETHOD ? wrap::STATIC : ( name == W_CLASSMETHOD ? wrap::CLASS : wrap::PROPERTY );
			made->function = given.items [ 0 ];

			if ( given.count == 2 )
				made->setter = given.items [ 1 ];

			out = value::adopt ( made );

			return true;

		}

		default:
			return type_error ( label, L" is not callable here" );

	}

}
