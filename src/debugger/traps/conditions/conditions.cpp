#include "debugger/traps/conditions/conditions.h"
#include "debugger/target/registers/registers.h"
#include "debugger/target/slots/slots.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/remote/session/session.h"
#include <windows.h>

bool debugger::condition_holds ( uint64_t address, HANDLE thread ) {

	base::text text;

	AcquireSRWLockShared ( &lock );

	for ( const condition_entry& item : conditions ) {

		if ( image_base + item.rva == address )
			text.set ( item.text.get ( ) );

	}

	ReleaseSRWLockShared ( &lock );

	if ( text.empty ( ) )
		return true;

	uint64_t registers [ 18 ] = { };
	bool valid = false;

	get_registers ( thread, registers );

	bool result = test_condition ( text.get ( ), registers, wide_target, valid );

	return !valid || result;

}

void debugger::set_condition ( uint64_t rva, const wchar_t* text ) {

	remote::set_condition ( rva, text );
	AcquireSRWLockExclusive ( &lock );

	for ( int32_t i = conditions.count ( ) - 1; i >= 0; i-- ) {

		if ( conditions [ static_cast < size_t > ( i ) ].rva == rva )
			conditions.remove_at ( static_cast < size_t > ( i ) );

	}

	if ( text && text [ 0 ] ) {

		condition_entry& item = conditions.emplace ( );

		item.rva = rva;
		item.text.set ( text );

	}

	ReleaseSRWLockExclusive ( &lock );

}

#endif

bool debugger::parse_value ( const wchar_t*& at, uint64_t& value ) {

	bool hex = at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' );
	bool any = false;

	if ( hex )
		at += 2;

	value = 0;

	while ( *at ) {

		wchar_t c = *at;
		uint32_t digit = 0;

		if ( c >= L'0' && c <= L'9' )
			digit = static_cast < uint32_t > ( c - L'0' );
		else if ( hex && c >= L'a' && c <= L'f' )
			digit = static_cast < uint32_t > ( c - L'a' + 10 );
		else if ( hex && c >= L'A' && c <= L'F' )
			digit = static_cast < uint32_t > ( c - L'A' + 10 );
		else
			break;

		value = value * ( hex ? 16 : 10 ) + digit;
		any = true;
		at++;

	}

	return any;

}

bool debugger::log_value ( const wchar_t*& at, const uint64_t* registers, register_set set, bool wide, log_reader read, void* context, uint64_t& value, int32_t depth ) {

	value = 0;

	if ( depth > 8 )
		return false;

	uint64_t total = 0;
	bool first = true;
	bool negative = false;

	for ( ;; ) {

		while ( *at == L' ' )
			at++;

		uint64_t term = 0;

		if ( *at == L'[' ) {

			at++;

			uint64_t inner = 0;

			if ( !log_value ( at, registers, set, wide, read, context, inner, depth + 1 ) )
				return false;

			while ( *at == L' ' )
				at++;

			if ( *at != L']' )
				return false;

			at++;

			uint64_t loaded = 0;

			if ( !read || !read ( context, inner, &loaded, wide ? 8 : 4 ) )
				return false;

			term = loaded;

		} else if ( *at >= L'0' && *at <= L'9' ) {

			const wchar_t* start = at;
			bool any = false;
			bool hex = at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' );

			if ( hex )
				at += 2;

			while ( ( *at >= L'0' && *at <= L'9' ) || ( *at >= L'a' && *at <= L'f' ) || ( *at >= L'A' && *at <= L'F' ) ) {

				wchar_t c = *at++;

				term = term * 16 + static_cast < uint64_t > ( c <= L'9' ? c - L'0' : ( c >= L'a' ? c - L'a' + 10 : c - L'A' + 10 ) );
				any = true;

			}

			if ( !any ) {

				at = start;

				return false;

			}

		} else {

			wchar_t name [ 16 ];
			int32_t length = 0;

			while ( length < 15 && ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) ) )
				name [ length++ ] = static_cast < wchar_t > ( *at >= L'a' && *at <= L'z' ? *at - 32 : *at ), at++;

			name [ length ] = 0;

			if ( !length )
				return false;

			int32_t found = set_register_find ( set, wide, name );

			if ( found < 0 && base::same_text ( name, L"PC" ) && set == register_set::X86 )
				found = 16;

			if ( found < 0 )
				return false;

			term = registers [ found ];

		}

		total = first ? term : ( negative ? total - term : total + term );
		first = false;

		while ( *at == L' ' )
			at++;

		if ( *at != L'+' && *at != L'-' )
			break;

		negative = *at == L'-';
		at++;

	}

	value = total;

	return true;

}

void debugger::format_log ( const wchar_t* text, const uint64_t* registers, register_set set, bool wide, log_reader read, void* context, base::writer& out ) {

	for ( const wchar_t* at = text; at && *at; ) {

		if ( *at != L'{' ) {

			out.add ( *at++ );

			continue;

		}

		at++;

		uint64_t value = 0;
		bool decimal = false;
		bool ok = log_value ( at, registers, set, wide, read, context, value, 0 );

		if ( ok && at [ 0 ] == L':' && ( at [ 1 ] == L'd' || at [ 1 ] == L'x' ) ) {

			decimal = at [ 1 ] == L'd';
			at += 2;

		}

		if ( !ok || *at != L'}' ) {

			while ( *at && *at != L'}' )
				at++;

			if ( *at )
				at++;

			out.add ( L"{?}" );

			continue;

		}

		at++;

		if ( decimal )
			out.number ( static_cast < int64_t > ( value ) );
		else
			out.add ( L"0x" ).hex ( value );

	}

}

bool debugger::test_condition ( const wchar_t* text, const uint64_t* registers, bool wide, bool& valid ) {

	return test_condition ( text, registers, register_set::X86, wide, valid );

}

bool debugger::test_condition ( const wchar_t* text, const uint64_t* registers, register_set set, bool wide, bool& valid ) {

	const wchar_t* at = text;
	wchar_t name [ 16 ];
	int32_t length = 0;
	uint64_t left = 0;
	uint64_t right = 0;

	valid = false;

	while ( *at == L' ' )
		at++;

	while ( length < 15 && ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) ) )
		name [ length++ ] = static_cast < wchar_t > ( *at >= L'a' && *at <= L'z' ? *at - 32 : *at ), at++;

	name [ length ] = 0;

	int32_t found = set_register_find ( set, wide, name );

	if ( found < 0 )
		return false;

	left = registers [ found ];

	while ( *at == L' ' )
		at++;

	wchar_t op [ 3 ] = { };
	int32_t op_length = 0;

	while ( op_length < 2 && ( *at == L'=' || *at == L'!' || *at == L'<' || *at == L'>' ) )
		op [ op_length++ ] = *at++;

	while ( *at == L' ' )
		at++;

	if ( !op_length || !parse_value ( at, right ) )
		return false;

	valid = true;

	if ( base::same_text ( op, L"==" ) || base::same_text ( op, L"=" ) )
		return left == right;

	if ( base::same_text ( op, L"!=" ) )
		return left != right;

	if ( base::same_text ( op, L"<" ) )
		return left < right;

	if ( base::same_text ( op, L">" ) )
		return left > right;

	if ( base::same_text ( op, L"<=" ) )
		return left <= right;

	if ( base::same_text ( op, L">=" ) )
		return left >= right;

	valid = false;

	return false;

}