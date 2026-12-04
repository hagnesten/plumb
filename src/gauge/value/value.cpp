#include "gauge/value/value.h"
#include "base/strings/strings.h"
#include "base/reals/reals.h"
#include "base/utf8/utf8.h"
#include "base/extended/extended.h"

const wchar_t* const gauge::type_names [ static_cast < int32_t > ( value_type::COUNT ) ] = { L"Byte", L"2 bytes", L"4 bytes", L"8 bytes", L"Float", L"Double", L"Text", L"UTF-16", L"Bytes" };

const wchar_t* const gauge::type_keys [ static_cast < int32_t > ( value_type::COUNT ) ] = { L"byte", L"word", L"dword", L"qword", L"float", L"double", L"ascii", L"utf16", L"bytes" };

const wchar_t* const gauge::rule_names [ static_cast < int32_t > ( rule::COUNT ) ] = { L"Exact", L"Bigger than", L"Smaller than", L"Between", L"Unknown", L"Changed", L"Unchanged", L"Increased", L"Decreased", L"Increased by", L"Decreased by" };

bool gauge::is_real ( value_type type ) {

	return type == value_type::FLOAT || type == value_type::DOUBLE;

}

bool gauge::is_sequence ( value_type type ) {

	return type == value_type::ASCII || type == value_type::UTF16 || type == value_type::BYTES;

}

bool gauge::needs_value ( rule test ) {

	return test == rule::EXACT || test == rule::BIGGER || test == rule::SMALLER || test == rule::BETWEEN || test == rule::INCREASED_BY || test == rule::DECREASED_BY;

}

bool gauge::needs_second ( rule test ) {

	return test == rule::BETWEEN;

}

bool gauge::needs_history ( rule test ) {

	return test == rule::CHANGED || test == rule::UNCHANGED || test == rule::INCREASED || test == rule::DECREASED || test == rule::INCREASED_BY || test == rule::DECREASED_BY;

}

int32_t gauge::fixed_size ( value_type type ) {

	switch ( type ) {

		case value_type::BYTE: return 1;
		case value_type::WORD: return 2;
		case value_type::DWORD: return 4;
		case value_type::QWORD: return 8;
		case value_type::FLOAT: return 4;
		case value_type::DOUBLE: return 8;
		default: return 0;

	}

}

int32_t gauge::query_size ( const query& q ) {

	return is_sequence ( q.type ) ? q.text.length : fixed_size ( q.type );

}

int32_t gauge::query_step ( const query& q ) {

	if ( !q.aligned )
		return 1;

	if ( q.type == value_type::UTF16 )
		return 2;

	if ( is_sequence ( q.type ) )
		return 1;

	return fixed_size ( q.type );

}

gauge::value_type gauge::type_from_key ( const wchar_t* key ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( value_type::COUNT ); i++ ) {

		if ( base::same_text ( key, type_keys [ i ] ) )
			return static_cast < value_type > ( i );

	}

	return value_type::DWORD;

}

int32_t gauge::typed_decimals ( const wchar_t* text ) {

	int32_t count = 0;
	bool after = false;

	for ( ; text && *text; text++ ) {

		if ( *text == L'.' || *text == L',' )
			after = true;
		else if ( *text == L'e' || *text == L'E' )
			break;
		else if ( after && *text >= L'0' && *text <= L'9' )
			count++;

	}

	return count;

}

bool gauge::parse_number ( value_type type, const wchar_t* text, bool hex, uint64_t& bits, double& real ) {

	bits = 0;
	real = 0.0;

	while ( text && *text == L' ' )
		text++;

	if ( !text || !*text )
		return false;

	if ( is_real ( type ) ) {

		wchar_t clean [ 64 ];
		int32_t length = 0;

		for ( ; *text && length < 63; text++ )
			clean [ length++ ] = *text == L',' ? L'.' : *text;

		while ( length > 0 && clean [ length - 1 ] == L' ' )
			length--;

		clean [ length ] = 0;

		base::extended exact;

		if ( !length || !base::extended_parse ( clean, length, exact ) )
			return false;

		real = base::extended_to_double ( exact );

		if ( type == value_type::FLOAT ) {

			float narrow = static_cast < float > ( real );
			uint32_t low = 0;

			__builtin_memcpy ( &low, &narrow, 4 );
			bits = low;

		} else
			__builtin_memcpy ( &bits, &real, 8 );

		return true;

	}

	bool negative = *text == L'-';

	if ( negative || *text == L'+' )
		text++;

	if ( text [ 0 ] == L'0' && ( text [ 1 ] == L'x' || text [ 1 ] == L'X' ) ) {

		hex = true;
		text += 2;

	}

	uint64_t value = 0;
	bool any = false;

	for ( ; *text; text++ ) {

		wchar_t c = *text;
		uint32_t digit = c >= L'0' && c <= L'9' ? static_cast < uint32_t > ( c - L'0' ) : ( hex && c >= L'a' && c <= L'f' ? static_cast < uint32_t > ( c - L'a' + 10 ) : ( hex && c >= L'A' && c <= L'F' ? static_cast < uint32_t > ( c - L'A' + 10 ) : 99 ) );

		if ( digit == 99 ) {

			if ( c == L' ' )
				continue;

			return false;

		}

		value = value * ( hex ? 16 : 10 ) + digit;
		any = true;

	}

	if ( !any )
		return false;

	if ( negative )
		value = 0 - value;

	int32_t size = fixed_size ( type );

	bits = size < 8 ? value & ( ( 1ull << ( size * 8 ) ) - 1 ) : value;
	real = negative ? -static_cast < double > ( 0 - value ) : static_cast < double > ( value );

	return true;

}

bool gauge::parse_pattern ( value_type type, const wchar_t* text, pattern& out ) {

	out = pattern ( );

	if ( !text )
		return false;

	if ( type == value_type::ASCII ) {

		char utf8 [ pattern_room ];
		int32_t length = base::utf8_from_wide ( text, base::text_length ( text ), utf8, pattern_room );

		for ( int32_t i = 0; i < length && i < pattern_room; i++ ) {

			out.bytes [ i ] = static_cast < uint8_t > ( utf8 [ i ] );
			out.mask [ i ] = 0xFF;

		}

		out.length = length > pattern_room ? pattern_room : length;

		return out.length > 0;

	}

	if ( type == value_type::UTF16 ) {

		for ( ; *text && out.length + 2 <= pattern_room; text++ ) {

			out.bytes [ out.length ] = static_cast < uint8_t > ( *text & 0xFF );
			out.bytes [ out.length + 1 ] = static_cast < uint8_t > ( ( *text >> 8 ) & 0xFF );
			out.mask [ out.length ] = 0xFF;
			out.mask [ out.length + 1 ] = 0xFF;
			out.length += 2;

		}

		return out.length > 0;

	}

	int32_t nibble = 0;
	uint8_t value = 0;
	uint8_t mask = 0;

	for ( ; *text; text++ ) {

		wchar_t c = *text;

		if ( c == L' ' || c == L',' || c == L'\t' ) {

			if ( nibble == 1 ) {

				if ( out.length >= pattern_room )
					return false;

				out.bytes [ out.length ] = static_cast < uint8_t > ( value >> 4 );
				out.mask [ out.length ] = static_cast < uint8_t > ( mask >> 4 );
				out.length++;
				nibble = 0;
				value = 0;
				mask = 0;

			}

			continue;

		}

		int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );
		bool wild = c == L'?' || c == L'*' || c == L'x' || c == L'X';

		if ( digit < 0 && !wild )
			return false;

		value = static_cast < uint8_t > ( ( value << 4 ) | ( wild ? 0 : digit ) );
		mask = static_cast < uint8_t > ( ( mask << 4 ) | ( wild ? 0 : 0xF ) );

		if ( wild )
			out.wild = true;

		if ( ++nibble == 2 ) {

			if ( out.length >= pattern_room )
				return false;

			out.bytes [ out.length ] = value;
			out.mask [ out.length ] = mask;
			out.length++;
			nibble = 0;
			value = 0;
			mask = 0;

		}

	}

	if ( nibble == 1 ) {

		if ( out.length >= pattern_room )
			return false;

		bool lone_wild = !( mask & 0xF );

		out.bytes [ out.length ] = lone_wild ? 0 : value;
		out.mask [ out.length ] = lone_wild ? 0 : 0xFF;
		out.length++;

	}

	return out.length > 0;

}

bool gauge::build_query ( query& q, value_type type, rule test, const wchar_t* a, const wchar_t* b, bool hex, base::writer& problem ) {

	bool aligned = q.aligned;
	bool case_blind = q.case_blind;

	q = query ( );
	q.type = type;
	q.test = test;
	q.aligned = aligned;
	q.case_blind = case_blind;
	problem.clear ( );

	if ( is_sequence ( type ) ) {

		if ( test != rule::EXACT && test != rule::CHANGED && test != rule::UNCHANGED && test != rule::UNKNOWN ) {

			problem.add ( L"Text and byte scans compare as Exact, Changed or Unchanged." );

			return false;

		}

		if ( test == rule::EXACT && !parse_pattern ( type, a, q.text ) ) {

			problem.add ( type == value_type::BYTES ? L"Type bytes like 48 8B ?? 05, with ?? for any byte." : L"Type the text to look for." );

			return false;

		}

		if ( test != rule::EXACT && !parse_pattern ( type, a, q.text ) ) {

			problem.add ( L"Type the text first so the scan knows its length." );

			return false;

		}

		return true;

	}

	if ( !needs_value ( test ) )
		return true;

	if ( !parse_number ( type, a, hex, q.first, q.low ) ) {

		problem.add ( is_real ( type ) ? L"Type a number like 2.5 or -0.75." : L"Type a number like 100, -5 or 0x1F." );

		return false;

	}

	if ( needs_second ( test ) ) {

		double other = 0.0;

		if ( !parse_number ( type, b, hex, q.second, other ) ) {

			problem.add ( L"Type the second number of the range." );

			return false;

		}

		q.high = other;

		if ( q.high < q.low ) {

			double swap = q.low;
			uint64_t bits = q.first;

			q.low = q.high;
			q.high = swap;
			q.first = q.second;
			q.second = bits;

		}

	}

	if ( is_real ( type ) && ( test == rule::EXACT || test == rule::INCREASED_BY || test == rule::DECREASED_BY ) ) {

		int32_t decimals = typed_decimals ( a );
		double step = 0.5;

		for ( int32_t i = 0; i < decimals && i < 15; i++ )
			step *= 0.1;

		q.tolerance = step;

	}

	return true;

}

uint64_t gauge::load_bits ( const uint8_t* at, int32_t size ) {

	uint64_t value = 0;

	__builtin_memcpy ( &value, at, static_cast < size_t > ( size < 8 ? size : 8 ) );

	return value;

}

double gauge::load_real ( value_type type, const uint8_t* at ) {

	if ( type == value_type::FLOAT ) {

		float value = 0.0f;

		__builtin_memcpy ( &value, at, 4 );

		return static_cast < double > ( value );

	}

	double value = 0.0;

	__builtin_memcpy ( &value, at, 8 );

	return value;

}

int64_t gauge::load_signed ( value_type type, const uint8_t* at ) {

	switch ( type ) {

		case value_type::BYTE: return at [ 0 ];
		case value_type::WORD: return static_cast < int16_t > ( static_cast < uint16_t > ( load_bits ( at, 2 ) ) );
		case value_type::DWORD: return static_cast < int32_t > ( static_cast < uint32_t > ( load_bits ( at, 4 ) ) );
		default: return static_cast < int64_t > ( load_bits ( at, 8 ) );

	}

}

bool gauge::test_first ( const query& q, const uint8_t* at ) {

	if ( q.test == rule::UNKNOWN )
		return true;

	if ( is_sequence ( q.type ) ) {

		const pattern& p = q.text;

		if ( q.case_blind && q.type != value_type::BYTES ) {

			int32_t unit = q.type == value_type::UTF16 ? 2 : 1;

			for ( int32_t i = 0; i < p.length; i += unit ) {

				uint8_t got = at [ i ];
				uint8_t want = p.bytes [ i ];

				if ( got >= 'A' && got <= 'Z' )
					got = static_cast < uint8_t > ( got + 32 );

				if ( want >= 'A' && want <= 'Z' )
					want = static_cast < uint8_t > ( want + 32 );

				if ( got != want || ( unit == 2 && at [ i + 1 ] != p.bytes [ i + 1 ] ) )
					return false;

			}

			return true;

		}

		if ( !p.wild )
			return __builtin_memcmp ( at, p.bytes, static_cast < size_t > ( p.length ) ) == 0;

		for ( int32_t i = 0; i < p.length; i++ ) {

			if ( ( at [ i ] & p.mask [ i ] ) != p.bytes [ i ] )
				return false;

		}

		return true;

	}

	if ( is_real ( q.type ) ) {

		double v = load_real ( q.type, at );

		if ( v != v )
			return false;

		switch ( q.test ) {

			case rule::EXACT: {

				double gap = v > q.low ? v - q.low : q.low - v;

				return gap < q.tolerance || v == q.low;

			}

			case rule::BIGGER: return v > q.low;
			case rule::SMALLER: return v < q.low;
			case rule::BETWEEN: return v >= q.low && v <= q.high;
			default: return false;

		}

	}

	int32_t size = fixed_size ( q.type );

	if ( q.test == rule::EXACT )
		return load_bits ( at, size ) == q.first;

	int64_t v = load_signed ( q.type, at );

	switch ( q.test ) {

		case rule::BIGGER: return static_cast < double > ( v ) > q.low;
		case rule::SMALLER: return static_cast < double > ( v ) < q.low;
		case rule::BETWEEN: return static_cast < double > ( v ) >= q.low && static_cast < double > ( v ) <= q.high;
		default: return false;

	}

}

bool gauge::test_next ( const query& q, const uint8_t* now, const uint8_t* before ) {

	int32_t size = query_size ( q );

	switch ( q.test ) {

		case rule::CHANGED: return __builtin_memcmp ( now, before, static_cast < size_t > ( size ) ) != 0;
		case rule::UNCHANGED: return __builtin_memcmp ( now, before, static_cast < size_t > ( size ) ) == 0;
		case rule::UNKNOWN: return true;
		default: break;

	}

	if ( is_sequence ( q.type ) || !needs_history ( q.test ) )
		return test_first ( q, now );

	if ( is_real ( q.type ) ) {

		double v = load_real ( q.type, now );
		double w = load_real ( q.type, before );

		if ( v != v || w != w )
			return false;

		switch ( q.test ) {

			case rule::INCREASED: return v > w;
			case rule::DECREASED: return v < w;

			case rule::INCREASED_BY:
			case rule::DECREASED_BY: {

				double moved = q.test == rule::INCREASED_BY ? v - w : w - v;
				double gap = moved > q.low ? moved - q.low : q.low - moved;

				return gap < q.tolerance || moved == q.low;

			}

			default: return false;

		}

	}

	int64_t v = load_signed ( q.type, now );
	int64_t w = load_signed ( q.type, before );

	switch ( q.test ) {

		case rule::INCREASED: return v > w;
		case rule::DECREASED: return v < w;

		case rule::INCREASED_BY:
		case rule::DECREASED_BY: {

			uint64_t moved = q.test == rule::INCREASED_BY ? static_cast < uint64_t > ( v ) - static_cast < uint64_t > ( w ) : static_cast < uint64_t > ( w ) - static_cast < uint64_t > ( v );

			if ( size < 8 )
				moved &= ( 1ull << ( size * 8 ) ) - 1;

			return moved == q.first;

		}

		default: return false;

	}

}

void gauge::format_value ( value_type type, const uint8_t* at, int32_t length, bool hex, base::writer& out ) {

	if ( type == value_type::ASCII || type == value_type::UTF16 ) {

		int32_t unit = type == value_type::UTF16 ? 2 : 1;

		for ( int32_t i = 0; i + unit <= length; i += unit ) {

			uint32_t c = unit == 2 ? static_cast < uint32_t > ( at [ i ] | ( at [ i + 1 ] << 8 ) ) : at [ i ];

			out.add ( c >= 32 && c != 127 && ( unit == 2 || c < 128 ) ? static_cast < wchar_t > ( c ) : L'.' );

		}

		return;

	}

	if ( type == value_type::BYTES ) {

		for ( int32_t i = 0; i < length; i++ ) {

			if ( i )
				out.add ( L' ' );

			out.hex ( at [ i ], 2 );

		}

		return;

	}

	if ( is_real ( type ) ) {

		wchar_t text [ 64 ];

		base::real_text ( load_real ( type, at ), type == value_type::FLOAT, text, 64 );
		out.add ( text );

		return;

	}

	int32_t size = fixed_size ( type );

	if ( hex )
		out.hex ( load_bits ( at, size ), size * 2 );
	else
		out.number ( load_signed ( type, at ) );

}

bool gauge::encode_value ( value_type type, const wchar_t* text, bool hex, uint8_t* out, int32_t room, int32_t& length ) {

	length = 0;

	if ( is_sequence ( type ) ) {

		pattern p;

		if ( !parse_pattern ( type, text, p ) || p.wild || p.length > room )
			return false;

		__builtin_memcpy ( out, p.bytes, static_cast < size_t > ( p.length ) );
		length = p.length;

		return true;

	}

	uint64_t bits = 0;
	double real = 0.0;
	int32_t size = fixed_size ( type );

	if ( size > room || !parse_number ( type, text, hex, bits, real ) )
		return false;

	__builtin_memcpy ( out, &bits, static_cast < size_t > ( size ) );
	length = size;

	return true;

}
