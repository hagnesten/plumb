#include "python/methods/methods.h"
#include "python/builtins/builtins.h"
#include "python/dict/dict.h"
#include "python/floats/floats.h"
#include "python/format/format.h"
#include "python/operators/operators.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"

wchar_t python::lower_char ( wchar_t c ) {

	if ( ( c >= L'A' && c <= L'Z' ) || ( c >= 0xC0 && c <= 0xDE && c != 0xD7 ) )
		return static_cast < wchar_t > ( c + 32 );

	return c;

}

wchar_t python::upper_char ( wchar_t c ) {

	if ( ( c >= L'a' && c <= L'z' ) || ( c >= 0xE0 && c <= 0xFE && c != 0xF7 ) )
		return static_cast < wchar_t > ( c - 32 );

	return c;

}

bool python::letter_char ( wchar_t c ) {

	return ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= 0xC0 && c != 0xD7 && c != 0xF7 && !space_char ( c ) );

}

bool python::digit_char ( wchar_t c ) {

	return c >= L'0' && c <= L'9';

}

void python::clamp_range ( int64_t length, int64_t& start, int64_t& end ) {

	if ( start < 0 ) {

		start += length;

		if ( start < 0 )
			start = 0;

	}

	if ( end < 0 ) {

		end += length;

		if ( end < 0 )
			end = 0;

	}

	if ( end > length )
		end = length;

}

int32_t python::find_text_at ( const wchar_t* hay, int32_t hay_length, const wchar_t* needle, int32_t needle_length, int32_t start, int32_t end, bool backwards ) {

	if ( end > hay_length )
		end = hay_length;

	if ( start > end || end - start < needle_length )
		return -1;

	if ( backwards ) {

		for ( int32_t i = end - needle_length; i >= start; i-- ) {

			if ( needle_length == 0 || __builtin_memcmp ( hay + i, needle, static_cast < size_t > ( needle_length ) * sizeof ( wchar_t ) ) == 0 )
				return i;

		}

		return -1;

	}

	for ( int32_t i = start; i + needle_length <= end; i++ ) {

		if ( needle_length == 0 || __builtin_memcmp ( hay + i, needle, static_cast < size_t > ( needle_length ) * sizeof ( wchar_t ) ) == 0 )
			return i;

	}

	return -1;

}

bool python::interpreter::has_native_method ( const value& self, int32_t name ) {

	if ( name < 0 || name >= W_COUNT_OF_WORDS )
		return false;

	if ( self.tag == kind::INT || self.tag == kind::BOOL || self.is ( shape::BIG ) )
		return name == W_BIT_LENGTH || name == W_TO_BYTES;

	if ( self.tag == kind::FLOAT )
		return name == W_IS_INTEGER;

	if ( self.tag != kind::OBJECT )
		return false;

	switch ( self.item->type ) {

		case shape::STR:

			switch ( name ) {

				case W_SPLIT:
				case W_RSPLIT:
				case W_JOIN:
				case W_STRIP:
				case W_LSTRIP:
				case W_RSTRIP:
				case W_STARTSWITH:
				case W_ENDSWITH:
				case W_FIND:
				case W_RFIND:
				case W_INDEX:
				case W_RINDEX:
				case W_COUNT:
				case W_REPLACE:
				case W_LOWER:
				case W_UPPER:
				case W_ISDIGIT:
				case W_ISALPHA:
				case W_ISALNUM:
				case W_ISSPACE:
				case W_ISUPPER:
				case W_ISLOWER:
				case W_CAPITALIZE:
				case W_TITLE:
				case W_SWAPCASE:
				case W_ZFILL:
				case W_CENTER:
				case W_LJUST:
				case W_RJUST:
				case W_SPLITLINES:
				case W_ENCODE:
				case W_PARTITION:
				case W_RPARTITION:
				case W_FORMAT:
					return true;

				default:
					return false;

			}

		case shape::LIST:

			switch ( name ) {

				case W_APPEND:
				case W_EXTEND:
				case W_INSERT:
				case W_POP:
				case W_REMOVE:
				case W_INDEX:
				case W_COUNT:
				case W_SORT:
				case W_REVERSE:
				case W_CLEAR:
				case W_COPY:
					return true;

				default:
					return false;

			}

		case shape::TUPLE:
			return name == W_INDEX || name == W_COUNT;

		case shape::DICT:

			switch ( name ) {

				case W_KEYS:
				case W_VALUES:
				case W_ITEMS:
				case W_GET:
				case W_POP:
				case W_SETDEFAULT:
				case W_UPDATE:
				case W_CLEAR:
				case W_COPY:
				case W_POPITEM:
					return true;

				default:
					return false;

			}

		case shape::SET:

			switch ( name ) {

				case W_ADD:
				case W_REMOVE:
				case W_DISCARD:
				case W_POP:
				case W_CLEAR:
				case W_COPY:
				case W_UNION:
				case W_INTERSECTION:
				case W_DIFFERENCE:
				case W_SYMMETRIC_DIFFERENCE:
				case W_ISSUBSET:
				case W_ISSUPERSET:
				case W_ISDISJOINT:
				case W_UPDATE:
					return true;

				default:
					return false;

			}

		case shape::BYTES:
			return name == W_DECODE || name == W_HEX || name == W_FIND || name == W_COUNT || name == W_STARTSWITH || name == W_ENDSWITH;

		case shape::GENERATOR:
			return name == W_SEND;

		default:
			return false;

	}

}

bool python::interpreter::call_native_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	if ( self.is ( shape::CLASS ) ) {

		int32_t native = as_class ( self )->native;

		if ( native == W_STR && name == W_JOIN ) {

			if ( given.count != 2 || !given.items [ 0 ].is ( shape::STR ) )
				return type_error ( L"str.join() needs a separator and an iterable" );

			arguments rest;

			rest.items = given.items + 1;
			rest.count = 1;

			return str_method ( W_JOIN, given.items [ 0 ], rest, out );

		}

		if ( native == W_DICT && name == W_FROMKEYS )
			return dict_method ( name, self, given, out );

		if ( native == W_INT && name == W_FROM_BYTES )
			return number_method ( name, self, given, out );

		if ( given.count < 1 )
			return type_error ( L"unbound method ", code.name_text ( name ), L"() needs an argument" );

		value receiver = given.items [ 0 ];

		if ( !is_instance ( receiver, self ) )
			return type_error ( L"descriptor '", code.name_text ( name ), L"' requires a matching object" );

		arguments rest = given;

		rest.items = given.items + 1;
		rest.count = given.count - 1;

		return call_native_method ( name, receiver, rest, out );

	}

	if ( self.tag == kind::INT || self.tag == kind::BOOL || self.tag == kind::FLOAT || self.is ( shape::BIG ) )
		return number_method ( name, self, given, out );

	switch ( self.item->type ) {

		case shape::STR:
			return str_method ( name, self, given, out );

		case shape::LIST:
		case shape::TUPLE:
			return list_method ( name, self, given, out );

		case shape::DICT:
			return dict_method ( name, self, given, out );

		case shape::SET:
			return set_method ( name, self, given, out );

		case shape::BYTES:
			return bytes_method ( name, self, given, out );

		case shape::GENERATOR: {

			if ( !expect_count ( given, 1, 1, L"send" ) )
				return false;

			int32_t got = resume ( static_cast < generator_object* > ( self.item ), given.items [ 0 ], out );

			if ( got < 0 )
				return false;

			if ( got == 0 ) {

				raised_line = 0;

				return raise_value ( new_exception ( W_STOP_ITERATION, value ( ) ) );

			}

			return true;

		}

		default:
			break;

	}

	return raise_text ( W_ATTRIBUTE_ERROR, L"'", type_name ( self ), L"' object has no such method" );

}

bool python::interpreter::str_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	const str_object* text = as_str ( self );
	const wchar_t* chars = text->text ( );
	int32_t length = text->size ( );
	const wchar_t* label = code.name_text ( name );

	auto text_argument = [ & ] ( int32_t index, const str_object*& result ) {

		if ( index >= given.count || !given.items [ index ].is ( shape::STR ) )
			return type_error ( label, L"() argument must be str, not ", index < given.count ? type_name ( given.items [ index ] ) : L"nothing" );

		result = as_str ( given.items [ index ] );

		return true;

	};

	auto range_arguments = [ & ] ( int32_t first, int64_t& start, int64_t& end ) {

		start = 0;
		end = length;

		if ( given.count > first && !given.items [ first ].none_value ( ) && !index_of ( given.items [ first ], start ) )
			return false;

		if ( given.count > first + 1 && !given.items [ first + 1 ].none_value ( ) && !index_of ( given.items [ first + 1 ], end ) )
			return false;

		clamp_range ( length, start, end );

		return true;

	};

	auto make_list_of = [ & ] ( base::list < value >& parts ) {

		sequence_object* made = new_sequence ( memory, shape::LIST );

		made->items = base::move ( parts );
		out = value::adopt ( made );

		return true;

	};

	switch ( name ) {

		case W_SPLIT:
		case W_RSPLIT: {

			const value* sep_given = keyword ( given, W_SEP );
			const value* max_given = keyword ( given, W_MAXSPLIT );
			const value* sep = given.count > 0 ? &given.items [ 0 ] : sep_given;
			int64_t limit = -1;

			if ( given.count > 1 && !index_of ( given.items [ 1 ], limit ) )
				return false;

			if ( max_given && !index_of ( *max_given, limit ) )
				return false;

			base::list < value > parts;
			bool backwards = name == W_RSPLIT;

			if ( !sep || sep->none_value ( ) ) {

				if ( !backwards ) {

					int32_t i = 0;
					int64_t splits = 0;

					while ( i < length && space_char ( chars [ i ] ) )
						i++;

					while ( i < length ) {

						if ( limit >= 0 && splits >= limit ) {

							parts.push ( make_str ( chars + i, length - i ) );

							break;

						}

						int32_t j = i;

						while ( j < length && !space_char ( chars [ j ] ) )
							j++;

						parts.push ( make_str ( chars + i, j - i ) );
						splits++;
						i = j;

						while ( i < length && space_char ( chars [ i ] ) )
							i++;

					}

				} else {

					int32_t i = length;
					int64_t splits = 0;
					base::list < value > reversed;

					while ( i > 0 && space_char ( chars [ i - 1 ] ) )
						i--;

					while ( i > 0 ) {

						if ( limit >= 0 && splits >= limit ) {

							reversed.push ( make_str ( chars, i ) );

							break;

						}

						int32_t j = i;

						while ( j > 0 && !space_char ( chars [ j - 1 ] ) )
							j--;

						reversed.push ( make_str ( chars + j, i - j ) );
						splits++;
						i = j;

						while ( i > 0 && space_char ( chars [ i - 1 ] ) )
							i--;

					}

					for ( int32_t k = reversed.count ( ) - 1; k >= 0; k-- )
						parts.push ( reversed [ static_cast < size_t > ( k ) ] );

				}

				return make_list_of ( parts );

			}

			if ( !sep->is ( shape::STR ) )
				return type_error ( L"must be str or None, not ", type_name ( *sep ) );

			const str_object* separator = as_str ( *sep );

			if ( separator->size ( ) == 0 )
				return raise_text ( W_VALUE_ERROR, L"empty separator" );

			if ( !backwards ) {

				int32_t i = 0;
				int64_t splits = 0;

				for ( ;; ) {

					int32_t found = limit >= 0 && splits >= limit ? -1 : find_text_at ( chars, length, separator->text ( ), separator->size ( ), i, length, false );

					if ( found < 0 ) {

						parts.push ( make_str ( chars + i, length - i ) );

						break;

					}

					parts.push ( make_str ( chars + i, found - i ) );
					i = found + separator->size ( );
					splits++;

				}

			} else {

				int32_t end = length;
				int64_t splits = 0;
				base::list < value > reversed;

				for ( ;; ) {

					int32_t found = limit >= 0 && splits >= limit ? -1 : find_text_at ( chars, length, separator->text ( ), separator->size ( ), 0, end, true );

					if ( found < 0 ) {

						reversed.push ( make_str ( chars, end ) );

						break;

					}

					reversed.push ( make_str ( chars + found + separator->size ( ), end - found - separator->size ( ) ) );
					end = found;
					splits++;

				}

				for ( int32_t k = reversed.count ( ) - 1; k >= 0; k-- )
					parts.push ( reversed [ static_cast < size_t > ( k ) ] );

			}

			return make_list_of ( parts );

		}

		case W_JOIN: {

			base::list < value > items;

			if ( !expect_count ( given, 1, 1, label ) || !materialize ( given.items [ 0 ], items ) )
				return false;

			base::list < wchar_t > result;

			for ( int32_t i = 0; i < items.count ( ); i++ ) {

				const value& item = items [ static_cast < size_t > ( i ) ];

				if ( !item.is ( shape::STR ) ) {

					base::list < wchar_t > message;

					append_text ( message, L"sequence item " );
					append_integer ( message, i );
					append_text ( message, L": expected str instance, " );
					append_text ( message, type_name ( item ) );
					append_text ( message, L" found" );
					message.push ( 0 );

					return type_error ( message.data ( ) );

				}

				if ( i )
					append_text ( result, chars, length );

				append_text ( result, as_str ( item )->text ( ), as_str ( item )->size ( ) );

			}

			out = text_value ( result );

			return true;

		}

		case W_STRIP:
		case W_LSTRIP:
		case W_RSTRIP: {

			const str_object* set = nullptr;

			if ( given.count > 0 && !given.items [ 0 ].none_value ( ) && !text_argument ( 0, set ) )
				return false;

			auto strippable = [ & ] ( wchar_t c ) {

				if ( !set )
					return space_char ( c );

				for ( int32_t k = 0; k < set->size ( ); k++ ) {

					if ( set->chars [ static_cast < size_t > ( k ) ] == c )
						return true;

				}

				return false;

			};

			int32_t start = 0;
			int32_t end = length;

			if ( name != W_RSTRIP ) {

				while ( start < end && strippable ( chars [ start ] ) )
					start++;

			}

			if ( name != W_LSTRIP ) {

				while ( end > start && strippable ( chars [ end - 1 ] ) )
					end--;

			}

			out = make_str ( chars + start, end - start );

			return true;

		}

		case W_STARTSWITH:
		case W_ENDSWITH: {

			int64_t start = 0;
			int64_t end = 0;

			if ( given.count < 1 || !range_arguments ( 1, start, end ) )
				return given.count < 1 ? type_error ( label, L"() takes at least 1 argument" ) : false;

			base::list < value > options;

			if ( given.items [ 0 ].is ( shape::TUPLE ) )
				options = as_sequence ( given.items [ 0 ] )->items;
			else
				options.push ( given.items [ 0 ] );

			bool holds = false;

			for ( const value& option : options ) {

				if ( !option.is ( shape::STR ) )
					return type_error ( label, L" first arg must be str or a tuple of str" );

				const str_object* part = as_str ( option );
				int64_t size = part->size ( );

				if ( end - start < size )
					continue;

				int64_t at = name == W_STARTSWITH ? start : end - size;

				if ( size == 0 || __builtin_memcmp ( chars + at, part->text ( ), static_cast < size_t > ( size ) * sizeof ( wchar_t ) ) == 0 )
					holds = true;

			}

			out = value::boolean ( holds );

			return true;

		}

		case W_FIND:
		case W_RFIND:
		case W_INDEX:
		case W_RINDEX:
		case W_COUNT: {

			const str_object* needle = nullptr;
			int64_t start = 0;
			int64_t end = 0;

			if ( !text_argument ( 0, needle ) || !range_arguments ( 1, start, end ) )
				return false;

			if ( name == W_COUNT ) {

				int64_t total = 0;

				if ( needle->size ( ) == 0 )
					total = end >= start ? end - start + 1 : 0;
				else {

					int32_t at = static_cast < int32_t > ( start );

					for ( ;; ) {

						int32_t found = find_text_at ( chars, length, needle->text ( ), needle->size ( ), at, static_cast < int32_t > ( end ), false );

						if ( found < 0 )
							break;

						total++;
						at = found + needle->size ( );

					}

				}

				out = value::integer ( total );

				return true;

			}

			bool backwards = name == W_RFIND || name == W_RINDEX;
			int32_t found = find_text_at ( chars, length, needle->text ( ), needle->size ( ), static_cast < int32_t > ( start ), static_cast < int32_t > ( end ), backwards );

			if ( found < 0 && ( name == W_INDEX || name == W_RINDEX ) )
				return raise_text ( W_VALUE_ERROR, L"substring not found" );

			out = value::integer ( found );

			return true;

		}

		case W_REPLACE: {

			const str_object* old = nullptr;
			const str_object* fresh = nullptr;
			int64_t limit = -1;

			if ( !text_argument ( 0, old ) || !text_argument ( 1, fresh ) )
				return false;

			if ( given.count > 2 && !index_of ( given.items [ 2 ], limit ) )
				return false;

			base::list < wchar_t > result;
			int64_t done = 0;

			if ( old->size ( ) == 0 ) {

				for ( int32_t i = 0; i <= length; i++ ) {

					if ( limit < 0 || done < limit ) {

						append_text ( result, fresh->text ( ), fresh->size ( ) );
						done++;

					}

					if ( i < length )
						result.push ( chars [ i ] );

				}

				out = text_value ( result );

				return true;

			}

			int32_t i = 0;

			for ( ;; ) {

				int32_t found = limit >= 0 && done >= limit ? -1 : find_text_at ( chars, length, old->text ( ), old->size ( ), i, length, false );

				if ( found < 0 ) {

					append_text ( result, chars + i, length - i );

					break;

				}

				append_text ( result, chars + i, found - i );
				append_text ( result, fresh->text ( ), fresh->size ( ) );
				i = found + old->size ( );
				done++;

			}

			out = text_value ( result );

			return true;

		}

		case W_LOWER:
		case W_UPPER:
		case W_SWAPCASE:
		case W_CAPITALIZE:
		case W_TITLE: {

			base::list < wchar_t > result;
			bool boundary = true;

			for ( int32_t i = 0; i < length; i++ ) {

				wchar_t c = chars [ i ];

				switch ( name ) {

					case W_LOWER:
						c = lower_char ( c );
						break;

					case W_UPPER:
						c = upper_char ( c );
						break;

					case W_SWAPCASE:
						c = lower_char ( c ) != c ? lower_char ( c ) : upper_char ( c );
						break;

					case W_CAPITALIZE:
						c = i == 0 ? upper_char ( c ) : lower_char ( c );
						break;

					default:
						c = boundary ? upper_char ( c ) : lower_char ( c );
						boundary = !letter_char ( chars [ i ] );
						break;

				}

				result.push ( c );

			}

			out = text_value ( result );

			return true;

		}

		case W_ISDIGIT:
		case W_ISALPHA:
		case W_ISALNUM:
		case W_ISSPACE: {

			bool holds = length > 0;

			for ( int32_t i = 0; i < length && holds; i++ ) {

				wchar_t c = chars [ i ];

				if ( name == W_ISDIGIT )
					holds = digit_char ( c );
				else if ( name == W_ISALPHA )
					holds = letter_char ( c );
				else if ( name == W_ISALNUM )
					holds = letter_char ( c ) || digit_char ( c );
				else
					holds = space_char ( c );

			}

			out = value::boolean ( holds );

			return true;

		}

		case W_ISUPPER:
		case W_ISLOWER: {

			bool cased = false;
			bool holds = true;

			for ( int32_t i = 0; i < length; i++ ) {

				wchar_t c = chars [ i ];
				bool is_lower = lower_char ( c ) == c && upper_char ( c ) != c;
				bool is_upper = upper_char ( c ) == c && lower_char ( c ) != c;

				if ( is_lower || is_upper )
					cased = true;

				if ( ( name == W_ISUPPER && is_lower ) || ( name == W_ISLOWER && is_upper ) )
					holds = false;

			}

			out = value::boolean ( cased && holds );

			return true;

		}

		case W_ZFILL:
		case W_CENTER:
		case W_LJUST:
		case W_RJUST: {

			int64_t width = 0;
			wchar_t fill = name == W_ZFILL ? L'0' : L' ';

			if ( given.count < 1 || !index_of ( given.items [ 0 ], width ) )
				return given.count < 1 ? type_error ( label, L"() takes at least 1 argument" ) : false;

			if ( given.count > 1 ) {

				const str_object* fill_text = nullptr;

				if ( !text_argument ( 1, fill_text ) )
					return false;

				if ( fill_text->size ( ) != 1 )
					return type_error ( L"The fill character must be exactly one character long" );

				fill = fill_text->chars [ 0 ];

			}

			if ( width <= length ) {

				out = self;

				return true;

			}

			int32_t padding = static_cast < int32_t > ( width ) - length;
			int32_t left = name == W_RJUST || name == W_ZFILL ? padding : ( name == W_LJUST ? 0 : ( padding / 2 + ( padding & static_cast < int32_t > ( width ) & 1 ) ) );
			base::list < wchar_t > result;
			int32_t start = 0;

			if ( name == W_ZFILL && length > 0 && ( chars [ 0 ] == L'-' || chars [ 0 ] == L'+' ) ) {

				result.push ( chars [ 0 ] );
				start = 1;

			}

			for ( int32_t i = 0; i < left; i++ )
				result.push ( fill );

			append_text ( result, chars + start, length - start );

			for ( int32_t i = left; i < padding; i++ )
				result.push ( fill );

			out = text_value ( result );

			return true;

		}

		case W_SPLITLINES: {

			bool keep = false;

			if ( given.count > 0 && !truthy ( given.items [ 0 ], keep ) )
				return false;

			base::list < value > parts;
			int32_t i = 0;

			while ( i < length ) {

				int32_t j = i;

				while ( j < length && chars [ j ] != L'\n' && chars [ j ] != L'\r' )
					j++;

				int32_t end = j;

				if ( j < length ) {

					if ( chars [ j ] == L'\r' && j + 1 < length && chars [ j + 1 ] == L'\n' )
						j++;

					j++;

				}

				parts.push ( make_str ( chars + i, ( keep ? j : end ) - i ) );
				i = j;

			}

			return make_list_of ( parts );

		}

		case W_ENCODE: {

			bytes_object* made = new_bytes ( memory );
			value held = value::adopt ( made );
			const value* encoding_given = keyword ( given, code.intern ( L"encoding", -1 ) );
			const value* encoding = given.count > 0 ? &given.items [ 0 ] : encoding_given;
			bool latin = false;
			bool ascii = false;

			if ( encoding && encoding->is ( shape::STR ) ) {

				base::list < wchar_t > lowered;

				for ( int32_t i = 0; i < as_str ( *encoding )->size ( ); i++ ) {

					wchar_t c = lower_char ( as_str ( *encoding )->chars [ static_cast < size_t > ( i ) ] );

					if ( c != L'-' && c != L'_' )
						lowered.push ( c );

				}

				lowered.push ( 0 );

				const wchar_t* word = lowered.data ( );

				latin = base::same_text ( word, L"latin1" ) || base::same_text ( word, L"iso88591" );
				ascii = base::same_text ( word, L"ascii" );

			}

			if ( latin || ascii ) {

				for ( int32_t i = 0; i < length; i++ ) {

					if ( chars [ i ] > ( ascii ? 0x7F : 0xFF ) )
						return raise_text ( W_VALUE_ERROR, ascii ? L"'ascii' codec can't encode character" : L"'latin-1' codec can't encode character" );

					made->data.push ( static_cast < uint8_t > ( chars [ i ] ) );

				}

				out = held;

				return true;

			}

			int32_t size = base::utf8_from_wide ( chars, length, nullptr, 0 );

			made->data.resize ( static_cast < size_t > ( size ) );

			if ( size > 0 )
				base::utf8_from_wide ( chars, length, reinterpret_cast < char* > ( made->data.data ( ) ), size );

			out = held;

			return true;

		}

		case W_PARTITION:
		case W_RPARTITION: {

			const str_object* separator = nullptr;

			if ( !text_argument ( 0, separator ) )
				return false;

			if ( separator->size ( ) == 0 )
				return raise_text ( W_VALUE_ERROR, L"empty separator" );

			int32_t found = find_text_at ( chars, length, separator->text ( ), separator->size ( ), 0, length, name == W_RPARTITION );
			sequence_object* made = new_sequence ( memory, shape::TUPLE );

			out = value::adopt ( made );

			if ( found < 0 ) {

				if ( name == W_PARTITION ) {

					made->items.push ( self );
					made->items.push ( make_str ( L"", 0 ) );
					made->items.push ( make_str ( L"", 0 ) );

				} else {

					made->items.push ( make_str ( L"", 0 ) );
					made->items.push ( make_str ( L"", 0 ) );
					made->items.push ( self );

				}

				return true;

			}

			made->items.push ( make_str ( chars, found ) );
			made->items.push ( given.items [ 0 ] );
			made->items.push ( make_str ( chars + found + separator->size ( ), length - found - separator->size ( ) ) );

			return true;

		}

		case W_FORMAT:
			return format_method ( self, given, out );

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"'str' object has no attribute '", label, L"'" );

	}

}

bool python::interpreter::list_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	sequence_object* items = as_sequence ( self );
	const wchar_t* label = code.name_text ( name );

	out = value::none ( );

	switch ( name ) {

		case W_APPEND:

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			items->items.push ( given.items [ 0 ] );

			return true;

		case W_EXTEND: {

			base::list < value > more;

			if ( !expect_count ( given, 1, 1, label ) || !materialize ( given.items [ 0 ], more ) )
				return false;

			for ( value& item : more )
				items->items.push ( base::move ( item ) );

			return true;

		}

		case W_INSERT: {

			int64_t index = 0;

			if ( !expect_count ( given, 2, 2, label ) || !index_of ( given.items [ 0 ], index ) )
				return false;

			if ( index < 0 ) {

				index += items->items.count ( );

				if ( index < 0 )
					index = 0;

			}

			if ( index > items->items.count ( ) )
				index = items->items.count ( );

			items->items.insert ( static_cast < size_t > ( index ), given.items [ 1 ] );

			return true;

		}

		case W_POP: {

			int64_t index = -1;

			if ( !expect_count ( given, 0, 1, label ) || ( given.count == 1 && !index_of ( given.items [ 0 ], index ) ) )
				return false;

			if ( items->items.empty ( ) )
				return raise_text ( W_INDEX_ERROR, L"pop from empty list" );

			if ( index < 0 )
				index += items->items.count ( );

			if ( index < 0 || index >= items->items.count ( ) )
				return raise_text ( W_INDEX_ERROR, L"pop index out of range" );

			out = items->items [ static_cast < size_t > ( index ) ];
			items->items.remove_at ( static_cast < size_t > ( index ) );

			return true;

		}

		case W_REMOVE:
		case W_INDEX:
		case W_COUNT: {

			if ( !expect_count ( given, 1, name == W_INDEX ? 3 : 1, label ) )
				return false;

			int64_t start = 0;
			int64_t end = items->items.count ( );

			if ( given.count > 1 && !index_of ( given.items [ 1 ], start ) )
				return false;

			if ( given.count > 2 && !index_of ( given.items [ 2 ], end ) )
				return false;

			clamp_range ( items->items.count ( ), start, end );

			int64_t total = 0;

			for ( int64_t i = start; i < end && i < items->items.count ( ); i++ ) {

				value candidate = items->items [ static_cast < size_t > ( i ) ];
				bool same = false;

				if ( !equal ( candidate, given.items [ 0 ], same ) )
					return false;

				if ( !same )
					continue;

				if ( name == W_REMOVE ) {

					items->items.remove_at ( static_cast < size_t > ( i ) );

					return true;

				}

				if ( name == W_INDEX ) {

					out = value::integer ( i );

					return true;

				}

				total++;

			}

			if ( name == W_COUNT ) {

				out = value::integer ( total );

				return true;

			}

			if ( name == W_REMOVE )
				return raise_text ( W_VALUE_ERROR, L"list.remove(x): x not in list" );

			return raise_text ( W_VALUE_ERROR, self.is ( shape::TUPLE ) ? L"tuple.index(x): x not in tuple" : L"list.index(x): x not in list" );

		}

		case W_SORT: {

			const value* key = keyword ( given, W_KEY );
			const value* reverse = keyword ( given, W_REVERSE );
			bool backwards = false;

			if ( given.count != 0 )
				return type_error ( L"sort() takes no positional arguments" );

			if ( reverse && !truthy ( *reverse, backwards ) )
				return false;

			base::list < value > working = items->items;

			if ( !sort_items ( working, key ? *key : value ( ), backwards ) )
				return false;

			items->items = base::move ( working );

			return true;

		}

		case W_REVERSE: {

			int32_t count = items->items.count ( );

			for ( int32_t i = 0; i < count / 2; i++ )
				base::swap ( items->items [ static_cast < size_t > ( i ) ], items->items [ static_cast < size_t > ( count - 1 - i ) ] );

			return true;

		}

		case W_CLEAR: {

			base::list < value > held = base::move ( items->items );

			return true;

		}

		case W_COPY: {

			sequence_object* made = new_sequence ( memory, shape::LIST );

			made->items = items->items;
			out = value::adopt ( made );

			return true;

		}

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"'list' object has no attribute '", label, L"'" );

	}

}

bool python::interpreter::dict_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	const wchar_t* label = code.name_text ( name );

	if ( self.is ( shape::CLASS ) ) {

		if ( name != W_FROMKEYS || given.count < 1 || given.count > 2 )
			return type_error ( L"dict.fromkeys() takes an iterable and an optional value" );

		base::list < value > keys;

		if ( !materialize ( given.items [ 0 ], keys ) )
			return false;

		dict_object* made = new_dict ( memory, shape::DICT );

		out = value::adopt ( made );

		for ( const value& key : keys ) {

			if ( !table_set ( made->map, key, given.count == 2 ? given.items [ 1 ] : value::none ( ) ) )
				return false;

		}

		return true;

	}

	table& map = as_dict ( self )->map;

	switch ( name ) {

		case W_KEYS:
		case W_VALUES:
		case W_ITEMS: {

			sequence_object* made = new_sequence ( memory, shape::LIST );

			out = value::adopt ( made );
			made->items.reserve ( static_cast < size_t > ( map.live ) );

			for ( const entry& item : map.entries ) {

				if ( item.key.empty ( ) )
					continue;

				if ( name == W_KEYS )
					made->items.push ( item.key );
				else if ( name == W_VALUES )
					made->items.push ( item.item );
				else {

					sequence_object* pair = new_sequence ( memory, shape::TUPLE );

					pair->items.push ( item.key );
					pair->items.push ( item.item );
					made->items.push ( value::adopt ( pair ) );

				}

			}

			return true;

		}

		case W_GET:
		case W_SETDEFAULT: {

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			bool found = false;

			if ( !table_get ( map, given.items [ 0 ], out, found ) )
				return false;

			if ( found )
				return true;

			out = given.count == 2 ? given.items [ 1 ] : value::none ( );

			if ( name == W_SETDEFAULT )
				return table_set ( map, given.items [ 0 ], out );

			return true;

		}

		case W_POP: {

			if ( !expect_count ( given, 1, 2, label ) )
				return false;

			bool found = false;

			if ( !table_remove ( map, given.items [ 0 ], found, out ) )
				return false;

			if ( found )
				return true;

			if ( given.count == 2 ) {

				out = given.items [ 1 ];

				return true;

			}

			raised_line = 0;

			return raise_value ( new_exception ( W_KEY_ERROR, given.items [ 0 ] ) );

		}

		case W_UPDATE: {

			if ( !expect_count ( given, 0, 1, label ) )
				return false;

			if ( given.count == 1 ) {

				const value& source = given.items [ 0 ];

				if ( source.is ( shape::DICT ) ) {

					table copy = as_dict ( source )->map;

					for ( const entry& item : copy.entries ) {

						if ( !item.key.empty ( ) && !table_set ( map, item.key, item.item ) )
							return false;

					}

				} else {

					base::list < value > pairs;

					if ( !materialize ( source, pairs ) || !update_pairs ( map, pairs ) )
						return false;

				}

			}

			for ( int32_t i = 0; i < given.named_count; i++ ) {

				if ( !table_set ( map, code.names [ static_cast < size_t > ( given.names [ i ] ) ], given.named [ i ] ) )
					return false;

			}

			out = value::none ( );

			return true;

		}

		case W_CLEAR: {

			table held = base::move ( map );

			out = value::none ( );

			return true;

		}

		case W_COPY: {

			dict_object* made = new_dict ( memory, shape::DICT );

			made->map = map;
			out = value::adopt ( made );

			return true;

		}

		case W_POPITEM: {

			for ( int32_t i = map.entries.count ( ) - 1; i >= 0; i-- ) {

				const entry& item = map.entries [ static_cast < size_t > ( i ) ];

				if ( item.key.empty ( ) )
					continue;

				sequence_object* pair = new_sequence ( memory, shape::TUPLE );
				value key = item.key;
				value removed;
				bool found = false;

				pair->items.push ( item.key );
				pair->items.push ( item.item );
				out = value::adopt ( pair );

				return table_remove ( map, key, found, removed );

			}

			return raise_value ( new_exception ( W_KEY_ERROR, make_str ( L"popitem(): dictionary is empty" ) ) );

		}

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"'dict' object has no attribute '", label, L"'" );

	}

}

bool python::interpreter::set_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	table& map = as_dict ( self )->map;
	const wchar_t* label = code.name_text ( name );

	auto as_set = [ & ] ( const value& source, value& result ) {

		if ( source.is ( shape::SET ) ) {

			result = source;

			return true;

		}

		base::list < value > items;

		if ( !materialize ( source, items ) )
			return false;

		dict_object* made = new_dict ( memory, shape::SET );

		result = value::adopt ( made );

		for ( const value& item : items ) {

			if ( !table_set ( made->map, item, value::none ( ) ) )
				return false;

		}

		return true;

	};

	out = value::none ( );

	switch ( name ) {

		case W_ADD:

			if ( !expect_count ( given, 1, 1, label ) )
				return false;

			return table_set ( map, given.items [ 0 ], value::none ( ) );

		case W_REMOVE:
		case W_DISCARD: {

			bool found = false;
			value removed;

			if ( !expect_count ( given, 1, 1, label ) || !table_remove ( map, given.items [ 0 ], found, removed ) )
				return false;

			if ( !found && name == W_REMOVE ) {

				raised_line = 0;

				return raise_value ( new_exception ( W_KEY_ERROR, given.items [ 0 ] ) );

			}

			return true;

		}

		case W_POP: {

			for ( const entry& item : map.entries ) {

				if ( item.key.empty ( ) )
					continue;

				value key = item.key;
				value removed;
				bool found = false;

				out = key;

				return table_remove ( map, key, found, removed );

			}

			return raise_value ( new_exception ( W_KEY_ERROR, make_str ( L"pop from an empty set" ) ) );

		}

		case W_CLEAR: {

			table held = base::move ( map );

			return true;

		}

		case W_COPY: {

			dict_object* made = new_dict ( memory, shape::SET );

			made->map = map;
			out = value::adopt ( made );

			return true;

		}

		case W_UNION:
		case W_INTERSECTION:
		case W_DIFFERENCE:
		case W_SYMMETRIC_DIFFERENCE:
		case W_UPDATE: {

			value result = self;

			if ( name != W_UPDATE ) {

				dict_object* made = new_dict ( memory, shape::SET );

				made->map = map;
				result = value::adopt ( made );

			}

			op mark = name == W_INTERSECTION ? op::AMPERSAND : ( name == W_DIFFERENCE ? op::MINUS : ( name == W_SYMMETRIC_DIFFERENCE ? op::CARET : op::PIPE ) );

			for ( int32_t i = 0; i < given.count; i++ ) {

				value other;
				value combined;

				if ( !as_set ( given.items [ i ], other ) || !binary ( mark, result, other, combined ) )
					return false;

				if ( name == W_UPDATE )
					as_dict ( self )->map = as_dict ( combined )->map;
				else
					result = combined;

			}

			out = name == W_UPDATE ? value::none ( ) : result;

			return true;

		}

		case W_ISSUBSET:
		case W_ISSUPERSET:
		case W_ISDISJOINT: {

			value other;
			bool holds = false;

			if ( !expect_count ( given, 1, 1, label ) || !as_set ( given.items [ 0 ], other ) )
				return false;

			if ( name == W_ISDISJOINT ) {

				value common;
				int64_t size = 0;

				if ( !binary ( op::AMPERSAND, self, other, common ) || !length_of ( common, size ) )
					return false;

				holds = size == 0;

			} else if ( !compare ( name == W_ISSUBSET ? op::LESS_EQUAL : op::GREATER_EQUAL, self, other, holds ) )
				return false;

			out = value::boolean ( holds );

			return true;

		}

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"'set' object has no attribute '", label, L"'" );

	}

}

bool python::interpreter::bytes_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	const bytes_object* data = as_bytes ( self );
	const wchar_t* label = code.name_text ( name );

	switch ( name ) {

		case W_DECODE: {

			const value* encoding_given = keyword ( given, code.intern ( L"encoding", -1 ) );
			const value* encoding = given.count > 0 ? &given.items [ 0 ] : encoding_given;
			bool latin = false;

			if ( encoding && encoding->is ( shape::STR ) ) {

				const str_object* word = as_str ( *encoding );

				latin = base::same_text ( word->text ( ), L"latin-1" ) || base::same_text ( word->text ( ), L"latin1" ) || base::same_text ( word->text ( ), L"ascii" ) || base::same_text ( word->text ( ), L"iso-8859-1" );

			}

			if ( latin ) {

				base::list < wchar_t > text;

				for ( uint8_t byte : data->data )
					text.push ( byte );

				out = text_value ( text );

				return true;

			}

			int32_t size = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data->data.data ( ) ), data->data.count ( ), nullptr, 0 );
			base::list < wchar_t > text;

			text.resize ( static_cast < size_t > ( size > 0 ? size : 0 ) );

			if ( size > 0 )
				base::wide_from_utf8 ( reinterpret_cast < const char* > ( data->data.data ( ) ), data->data.count ( ), text.data ( ), size );

			out = text_value ( text );

			return true;

		}

		case W_HEX: {

			base::list < wchar_t > text;
			const wchar_t* digits = L"0123456789abcdef";

			for ( uint8_t byte : data->data ) {

				text.push ( digits [ byte >> 4 ] );
				text.push ( digits [ byte & 0xF ] );

			}

			out = text_value ( text );

			return true;

		}

		case W_FIND:
		case W_COUNT:
		case W_STARTSWITH:
		case W_ENDSWITH: {

			if ( given.count < 1 )
				return type_error ( label, L"() takes at least 1 argument" );

			base::list < uint8_t > needle;

			if ( given.items [ 0 ].is ( shape::BYTES ) )
				needle = as_bytes ( given.items [ 0 ] )->data;
			else {

				int64_t byte = 0;

				if ( !index_of ( given.items [ 0 ], byte ) )
					return false;

				needle.push ( static_cast < uint8_t > ( byte ) );

			}

			int32_t length = data->data.count ( );
			int32_t size = needle.count ( );

			auto matches = [ & ] ( int32_t at ) {

				return at >= 0 && at + size <= length && ( size == 0 || __builtin_memcmp ( data->data.data ( ) + at, needle.data ( ), static_cast < size_t > ( size ) ) == 0 );

			};

			if ( name == W_STARTSWITH || name == W_ENDSWITH ) {

				out = value::boolean ( matches ( name == W_STARTSWITH ? 0 : length - size ) );

				return true;

			}

			int64_t total = 0;
			int64_t first = -1;

			for ( int32_t i = 0; i + size <= length; i++ ) {

				if ( !matches ( i ) )
					continue;

				if ( first < 0 )
					first = i;

				total++;

				if ( size )
					i += size - 1;

			}

			out = value::integer ( name == W_FIND ? first : total );

			return true;

		}

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"'bytes' object has no attribute '", label, L"'" );

	}

}

bool python::interpreter::number_method ( int32_t name, const value& self, const arguments& given, value& out ) {

	const wchar_t* label = code.name_text ( name );

	auto byte_order = [ & ] ( int32_t index, bool& little ) {

		const value* given_order = keyword ( given, W_BYTEORDER );
		const value* order = given.count > index ? &given.items [ index ] : given_order;

		little = false;

		if ( !order )
			return true;

		if ( !order->is ( shape::STR ) )
			return type_error ( L"byteorder must be a str" );

		if ( base::same_text ( as_str ( *order )->text ( ), L"little" ) )
			little = true;
		else if ( !base::same_text ( as_str ( *order )->text ( ), L"big" ) )
			return raise_text ( W_VALUE_ERROR, L"byteorder must be either 'little' or 'big'" );

		return true;

	};

	bool is_signed = false;
	const value* signed_given = keyword ( given, W_SIGNED );

	if ( signed_given && !truthy ( *signed_given, is_signed ) )
		return false;

	if ( self.is ( shape::CLASS ) ) {

		if ( name != W_FROM_BYTES || given.count < 1 )
			return type_error ( L"int.from_bytes() needs bytes" );

		bool little = false;
		base::list < uint8_t > data;

		if ( !byte_order ( 1, little ) )
			return false;

		if ( given.items [ 0 ].is ( shape::BYTES ) )
			data = as_bytes ( given.items [ 0 ] )->data;
		else {

			base::list < value > items;

			if ( !materialize ( given.items [ 0 ], items ) )
				return false;

			for ( const value& item : items ) {

				int64_t byte = 0;

				if ( !index_of ( item, byte ) )
					return false;

				data.push ( static_cast < uint8_t > ( byte ) );

			}

		}

		big number;
		int32_t count = data.count ( );

		for ( int32_t i = 0; i < count; i++ )
			big_multiply_small ( number, 256, data [ static_cast < size_t > ( little ? count - 1 - i : i ) ] );

		if ( is_signed && count > 0 && ( data [ static_cast < size_t > ( little ? count - 1 : 0 ) ] & 0x80 ) ) {

			big power;
			big one;

			big_from_signed ( one, 1 );
			big_shift_left ( power, one, static_cast < int64_t > ( count ) * 8 );
			big_subtract ( number, number, power );

		}

		out = big_value ( number );

		return true;

	}

	switch ( name ) {

		case W_BIT_LENGTH: {

			big number;

			to_big ( self, number );
			out = value::integer ( big_bit_length ( number ) );

			return true;

		}

		case W_TO_BYTES: {

			int64_t length = 1;
			bool little = false;

			if ( given.count > 0 && !index_of ( given.items [ 0 ], length ) )
				return false;

			if ( !byte_order ( 1, little ) )
				return false;

			if ( length < 0 || length > 0x1000000 )
				return raise_text ( W_VALUE_ERROR, L"length argument must be non-negative" );

			big number;

			to_big ( self, number );

			if ( number.negative && !is_signed )
				return raise_text ( W_OVERFLOW_ERROR, L"can't convert negative int to unsigned" );

			big one;
			big limit;

			big_from_signed ( one, 1 );
			big_shift_left ( limit, one, length * 8 - ( is_signed ? 1 : 0 ) );

			big magnitude = number;

			if ( number.negative ) {

				big negative_limit = limit;

				negative_limit.negative = true;

				if ( length == 0 || big_compare ( number, negative_limit ) < 0 )
					return raise_text ( W_OVERFLOW_ERROR, L"int too big to convert" );

				big full;

				big_shift_left ( full, one, length * 8 );
				big_add ( magnitude, number, full );

			} else if ( big_compare ( number, limit ) >= 0 && !( length == 0 && big_zero ( number ) ) )
				return raise_text ( W_OVERFLOW_ERROR, L"int too big to convert" );

			bytes_object* made = new_bytes ( memory );

			out = value::adopt ( made );
			made->data.fill ( static_cast < size_t > ( length ), 0 );

			for ( int64_t i = 0; i < length; i++ ) {

				uint32_t limb = i / 4 < magnitude.limbs.count ( ) ? magnitude.limbs [ static_cast < size_t > ( i / 4 ) ] : 0;
				uint8_t byte = static_cast < uint8_t > ( limb >> ( ( i % 4 ) * 8 ) );

				made->data [ static_cast < size_t > ( little ? i : length - 1 - i ) ] = byte;

			}

			return true;

		}

		case W_IS_INTEGER:
			out = value::boolean ( float_finite ( self.decimal ) && float_trunc ( self.decimal ) == self.decimal );
			return true;

		default:
			return raise_text ( W_ATTRIBUTE_ERROR, L"number has no attribute '", label, L"'" );

	}

}
