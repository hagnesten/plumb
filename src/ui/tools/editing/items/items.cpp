#include "ui/tools/editing/items/items.h"
#include "base/strings/strings.h"

bool ui::parse_item ( const wchar_t* text, item_shape& out ) {

	static const wchar_t* const words [ 9 ] = { L"byte", L"word", L"dword", L"qword", L"float", L"double", L"ascii", L"utf16", L"func" };

	if ( !text )
		return false;

	int32_t length = 0;

	while ( text [ length ] && text [ length ] != L' ' )
		length++;

	for ( int32_t i = 0; i < 9; i++ ) {

		if ( base::text_length ( words [ i ] ) != length )
			continue;

		bool same = true;

		for ( int32_t k = 0; k < length && same; k++ )
			same = words [ i ] [ k ] == text [ k ];

		if ( !same )
			continue;

		out.kind = static_cast < item_kind > ( i );
		out.count = 1;

		const wchar_t* at = text + length;

		while ( *at == L' ' )
			at++;

		if ( *at ) {

			uint32_t count = 0;

			for ( ; *at >= L'0' && *at <= L'9'; at++ )
				count = count * 10 + static_cast < uint32_t > ( *at - L'0' );

			if ( *at || !count || count > 0x100000 )
				return false;

			out.count = count;

		}

		return true;

	}

	return false;

}

void ui::write_item ( const item_shape& shape, base::writer& out ) {

	static const wchar_t* const words [ 9 ] = { L"byte", L"word", L"dword", L"qword", L"float", L"double", L"ascii", L"utf16", L"func" };

	out.add ( words [ static_cast < int32_t > ( shape.kind ) ] );

	if ( shape.count > 1 )
		out.add ( L" " ).number ( shape.count );

}

uint32_t ui::item_stride ( item_kind kind ) {

	switch ( kind ) {

		case item_kind::WORD: return 2;
		case item_kind::DWORD: return 4;
		case item_kind::FLOAT: return 4;
		case item_kind::QWORD: return 8;
		case item_kind::DOUBLE: return 8;
		default: return 1;

	}

}

const wchar_t* ui::item_directive ( item_kind kind ) {

	switch ( kind ) {

		case item_kind::WORD: return L"dw";
		case item_kind::DWORD: return L"dd";
		case item_kind::FLOAT: return L"dd";
		case item_kind::QWORD: return L"dq";
		case item_kind::DOUBLE: return L"dq";
		case item_kind::UTF16: return L"du";
		default: return L"db";

	}

}

void ui::item_value ( item_kind kind, const uint8_t* bytes, int32_t available, base::writer& out ) {

	uint64_t raw = 0;
	int32_t size = static_cast < int32_t > ( item_stride ( kind ) );

	if ( kind == item_kind::ASCII || kind == item_kind::UTF16 ) {

		int32_t step = kind == item_kind::UTF16 ? 2 : 1;

		out.add ( L"\"" );

		for ( int32_t i = 0; i + step <= available && i < 480; i += step ) {

			wchar_t ch = static_cast < wchar_t > ( bytes [ i ] | ( step == 2 ? bytes [ i + 1 ] << 8 : 0 ) );

			if ( !ch )
				break;

			if ( ch == L'\n' )
				out.add ( L"\\n" );
			else if ( ch == L'\t' )
				out.add ( L"\\t" );
			else if ( ch == L'\r' )
				out.add ( L"\\r" );
			else if ( ch == L'"' )
				out.add ( L"\\\"" );
			else if ( ch < 0x20 || ( step == 1 && ch >= 0x7F ) )
				out.add ( L"\\x" ).hex ( static_cast < uint64_t > ( ch ), 2 );
			else
				out.add ( ch );

		}

		out.add ( L"\", 0" );

		return;

	}

	if ( available < size ) {

		out.add ( L"?" );

		return;

	}

	for ( int32_t i = 0; i < size; i++ )
		raw |= static_cast < uint64_t > ( bytes [ i ] ) << ( i * 8 );

	if ( kind == item_kind::FLOAT ) {

		uint32_t bits = static_cast < uint32_t > ( raw );
		float value = 0.0f;

		__builtin_memcpy ( &value, &bits, 4 );
		out.fixed ( static_cast < double > ( value ), 6 );

		return;

	}

	if ( kind == item_kind::DOUBLE ) {

		double value = 0.0;

		__builtin_memcpy ( &value, &raw, 8 );
		out.fixed ( value, 6 );

		return;

	}

	if ( raw < 10 ) {

		out.number ( static_cast < int64_t > ( raw ) );

		return;

	}

	uint64_t top = raw;

	while ( top >= 16 )
		top >>= 4;

	if ( top >= 10 )
		out.add ( L"0" );

	out.hex ( raw ).add ( L"h" );

}

uint64_t ui::text_item_size ( const uint8_t* bytes, uint64_t available, bool wide ) {

	uint64_t step = wide ? 2 : 1;
	uint64_t at = 0;

	while ( at + step <= available && at < 4096 ) {

		bool zero = !bytes [ at ] && ( !wide || !bytes [ at + 1 ] );

		at += step;

		if ( zero )
			return at;

	}

	return at ? at : step;

}
