#include "fitting/values/values.h"
#include "base/reals/reals.h"
#include "base/strings/strings.h"
#include "base/extended/extended.h"

void fitting::format_hex ( const uint8_t* bytes, int32_t size, base::writer& out ) {

	for ( int32_t i = 0; i < size; i++ ) {

		if ( i )
			out.add ( L' ' );

		out.hex ( bytes [ i ], 2 );

	}

}

void fitting::format_value ( const node& item, const uint8_t* bytes, int32_t size, int32_t pointer_size, base::writer& out ) {

	auto load = [ & ] ( int32_t at, int32_t width ) {

		uint64_t value = 0;

		if ( at + width <= size )
			__builtin_memcpy ( &value, bytes + at, static_cast < size_t > ( width ) );

		return value;

	};

	auto real = [ & ] ( double value, bool single ) {

		wchar_t text [ 64 ];

		base::real_text ( value, single, text, 64 );
		out.add ( text );

	};

	auto single_at = [ & ] ( int32_t at ) {

		float value = 0.0f;
		uint32_t bits = static_cast < uint32_t > ( load ( at, 4 ) );

		__builtin_memcpy ( &value, &bits, 4 );

		return static_cast < double > ( value );

	};

	switch ( item.type ) {

		case kind::HEX8:
		case kind::HEX16:
		case kind::HEX32:
		case kind::HEX64:
			format_hex ( bytes, size, out );
			return;

		case kind::INT8: out.number ( static_cast < int8_t > ( load ( 0, 1 ) ) ); return;
		case kind::INT16: out.number ( static_cast < int16_t > ( load ( 0, 2 ) ) ); return;
		case kind::INT32: out.number ( static_cast < int32_t > ( load ( 0, 4 ) ) ); return;
		case kind::INT64: out.number ( static_cast < int64_t > ( load ( 0, 8 ) ) ); return;
		case kind::UINT8: out.number ( static_cast < int64_t > ( load ( 0, 1 ) ) ); return;
		case kind::UINT16: out.number ( static_cast < int64_t > ( load ( 0, 2 ) ) ); return;
		case kind::UINT32: out.number ( static_cast < int64_t > ( load ( 0, 4 ) ) ); return;

		case kind::UINT64: {

			uint64_t value = load ( 0, 8 );

			if ( value >> 63 )
				out.add ( L"0x" ).hex ( value );
			else
				out.number ( static_cast < int64_t > ( value ) );

			return;

		}

		case kind::BOOL: out.add ( load ( 0, 1 ) ? L"true" : L"false" ); return;
		case kind::FLOAT: real ( single_at ( 0 ), true ); return;

		case kind::DOUBLE: {

			double value = 0.0;
			uint64_t bits = load ( 0, 8 );

			__builtin_memcpy ( &value, &bits, 8 );
			real ( value, false );

			return;

		}

		case kind::VEC2:
		case kind::VEC3:
		case kind::VEC4:
		case kind::MAT3:
		case kind::MAT4: {

			int32_t count = fixed_size ( item.type, pointer_size ) / 4;
			int32_t row = item.type == kind::MAT3 ? 3 : ( item.type == kind::MAT4 ? 4 : count );

			out.add ( L"(" );

			for ( int32_t i = 0; i < count; i++ ) {

				if ( i && i % row == 0 )
					out.add ( L"; " );
				else if ( i )
					out.add ( L", " );

				real ( single_at ( i * 4 ), true );

			}

			out.add ( L")" );

			return;

		}

		case kind::TEXT: {

			out.add ( L"\"" );

			for ( int32_t i = 0; i < size && bytes [ i ]; i++ )
				out.add ( bytes [ i ] >= 32 && bytes [ i ] < 127 ? static_cast < wchar_t > ( bytes [ i ] ) : L'.' );

			out.add ( L"\"" );

			return;

		}

		case kind::WTEXT: {

			out.add ( L"L\"" );

			for ( int32_t i = 0; i + 1 < size; i += 2 ) {

				uint32_t c = static_cast < uint32_t > ( bytes [ i ] | ( bytes [ i + 1 ] << 8 ) );

				if ( !c )
					break;

				out.add ( c >= 32 && c != 127 ? static_cast < wchar_t > ( c ) : L'.' );

			}

			out.add ( L"\"" );

			return;

		}

		case kind::ARRAY:
		case kind::INSTANCE:
			return;

		default:
			out.hex ( load ( 0, pointer_size ), pointer_size * 2 );
			return;

	}

}

bool fitting::encode_value ( const node& item, const wchar_t* text, int32_t pointer_size, uint8_t* out, int32_t room, int32_t& length ) {

	length = 0;

	if ( !text )
		return false;

	while ( *text == L' ' )
		text++;

	auto integer = [ & ] ( const wchar_t* at, int64_t& value ) {

		bool negative = *at == L'-';
		bool hex = false;
		uint64_t magnitude = 0;
		bool any = false;

		if ( negative || *at == L'+' )
			at++;

		if ( at [ 0 ] == L'0' && ( at [ 1 ] == L'x' || at [ 1 ] == L'X' ) ) {

			hex = true;
			at += 2;

		}

		if ( is_hex ( item.type ) || is_pointer ( item.type ) )
			hex = true;

		for ( ; *at && *at != L' ' && *at != L','; at++ ) {

			wchar_t c = *at;
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( hex && c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( hex && c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				return false;

			magnitude = magnitude * ( hex ? 16 : 10 ) + static_cast < uint64_t > ( digit );
			any = true;

		}

		value = negative ? -static_cast < int64_t > ( magnitude ) : static_cast < int64_t > ( magnitude );

		return any;

	};

	auto real = [ & ] ( const wchar_t* at, int32_t span, double& value ) {

		base::extended exact;

		return base::extended_parse ( at, span, exact ) && ( value = base::extended_to_double ( exact ), true );

	};

	int32_t size = fixed_size ( item.type, pointer_size );

	switch ( item.type ) {

		case kind::FLOAT:
		case kind::DOUBLE: {

			double value = 0.0;

			if ( !real ( text, base::text_length ( text ), value ) || size > room )
				return false;

			if ( item.type == kind::FLOAT ) {

				float narrow = static_cast < float > ( value );

				__builtin_memcpy ( out, &narrow, 4 );

			} else
				__builtin_memcpy ( out, &value, 8 );

			length = size;

			return true;

		}

		case kind::VEC2:
		case kind::VEC3:
		case kind::VEC4:
		case kind::MAT3:
		case kind::MAT4: {

			int32_t count = size / 4;
			int32_t made = 0;
			const wchar_t* at = text;

			if ( size > room )
				return false;

			while ( *at && made < count ) {

				while ( *at == L' ' || *at == L',' || *at == L'(' || *at == L')' || *at == L';' )
					at++;

				const wchar_t* start = at;

				while ( *at && *at != L' ' && *at != L',' && *at != L')' && *at != L';' )
					at++;

				double value = 0.0;

				if ( at == start || !real ( start, static_cast < int32_t > ( at - start ), value ) )
					return false;

				float narrow = static_cast < float > ( value );

				__builtin_memcpy ( out + made * 4, &narrow, 4 );
				made++;

			}

			if ( made != count )
				return false;

			length = size;

			return true;

		}

		case kind::BOOL:

			if ( room < 1 )
				return false;

			out [ 0 ] = base::same_text ( text, L"true" ) || base::same_text ( text, L"1" ) ? 1 : 0;

			if ( !out [ 0 ] && !base::same_text ( text, L"false" ) && !base::same_text ( text, L"0" ) )
				return false;

			length = 1;

			return true;

		case kind::TEXT: {

			int32_t limit = item.length > 0 ? item.length : 1;

			for ( ; text [ length ] && length < limit && length < room; length++ )
				out [ length ] = static_cast < uint8_t > ( text [ length ] < 128 ? text [ length ] : '?' );

			if ( length < limit && length < room )
				out [ length++ ] = 0;

			return true;

		}

		case kind::WTEXT: {

			int32_t limit = ( item.length > 0 ? item.length : 1 ) * 2;
			int32_t i = 0;

			for ( ; text [ i ] && length + 2 <= limit && length + 2 <= room; i++ ) {

				out [ length++ ] = static_cast < uint8_t > ( text [ i ] & 0xFF );
				out [ length++ ] = static_cast < uint8_t > ( text [ i ] >> 8 );

			}

			if ( length + 2 <= limit && length + 2 <= room ) {

				out [ length++ ] = 0;
				out [ length++ ] = 0;

			}

			return true;

		}

		case kind::ARRAY:
		case kind::INSTANCE:
			return false;

		default: {

			int64_t value = 0;

			if ( size <= 0 || size > room || !integer ( text, value ) )
				return false;

			__builtin_memcpy ( out, &value, static_cast < size_t > ( size ) );
			length = size;

			return true;

		}

	}

}

void fitting::c_type ( const model& m, const node& item, base::writer& out ) {

	auto class_name = [ & ] ( int32_t target ) {

		if ( target >= 0 && target < m.classes.count ( ) )
			out.add ( m.classes [ static_cast < size_t > ( target ) ].name.get ( ) );
		else
			out.add ( L"void" );

	};

	switch ( item.type ) {

		case kind::HEX8:
		case kind::HEX16:
		case kind::HEX32:
		case kind::HEX64:
		case kind::UINT8: out.add ( L"uint8_t" ); return;
		case kind::INT8: out.add ( L"int8_t" ); return;
		case kind::INT16: out.add ( L"int16_t" ); return;
		case kind::INT32: out.add ( L"int32_t" ); return;
		case kind::INT64: out.add ( L"int64_t" ); return;
		case kind::UINT16: out.add ( L"uint16_t" ); return;
		case kind::UINT32: out.add ( L"uint32_t" ); return;
		case kind::UINT64: out.add ( L"uint64_t" ); return;
		case kind::BOOL: out.add ( L"bool" ); return;
		case kind::FLOAT: out.add ( L"float" ); return;
		case kind::DOUBLE: out.add ( L"double" ); return;
		case kind::VEC2: out.add ( L"Vector2" ); return;
		case kind::VEC3: out.add ( L"Vector3" ); return;
		case kind::VEC4: out.add ( L"Vector4" ); return;
		case kind::MAT3: out.add ( L"Matrix3x3" ); return;
		case kind::MAT4: out.add ( L"Matrix4x4" ); return;
		case kind::TEXT: out.add ( L"char" ); return;
		case kind::WTEXT: out.add ( L"wchar_t" ); return;
		case kind::TEXT_POINTER: out.add ( L"char*" ); return;
		case kind::WTEXT_POINTER: out.add ( L"wchar_t*" ); return;
		case kind::POINTER: class_name ( item.target ); out.add ( L"*" ); return;
		case kind::INSTANCE: class_name ( item.target ); return;
		case kind::FUNCTION: out.add ( L"void*" ); return;

		case kind::VTABLE:
			out.add ( L"void**" );
			return;

		case kind::ARRAY: {

			node inner;

			inner.type = item.element;
			inner.target = item.target;
			c_type ( m, inner, out );

			return;

		}

		default:
			return;

	}

}

void fitting::c_suffix ( const node& item, base::writer& out ) {

	if ( item.type == kind::TEXT || item.type == kind::WTEXT || item.type == kind::ARRAY )
		out.add ( L"[" ).number ( item.length > 0 ? item.length : 1 ).add ( L"]" );

}

void fitting::plain_type ( const model& m, const node& item, base::writer& out ) {

	switch ( item.type ) {

		case kind::INT8: out.add ( L"char" ); return;
		case kind::INT16: out.add ( L"__int16" ); return;
		case kind::INT32: out.add ( L"int" ); return;
		case kind::INT64: out.add ( L"__int64" ); return;
		case kind::UINT8: out.add ( L"unsigned __int8" ); return;
		case kind::UINT16: out.add ( L"unsigned __int16" ); return;
		case kind::UINT32: out.add ( L"unsigned int" ); return;
		case kind::UINT64: out.add ( L"unsigned __int64" ); return;
		case kind::BOOL: out.add ( L"bool" ); return;
		case kind::FLOAT: out.add ( L"float" ); return;
		case kind::DOUBLE: out.add ( L"double" ); return;
		case kind::VEC2: out.add ( L"float[2]" ); return;
		case kind::VEC3: out.add ( L"float[3]" ); return;
		case kind::VEC4: out.add ( L"float[4]" ); return;
		case kind::MAT3: out.add ( L"float[9]" ); return;
		case kind::MAT4: out.add ( L"float[16]" ); return;
		case kind::TEXT: out.add ( L"char[" ).number ( item.length > 0 ? item.length : 1 ).add ( L"]" ); return;
		case kind::WTEXT: out.add ( L"wchar_t[" ).number ( item.length > 0 ? item.length : 1 ).add ( L"]" ); return;
		case kind::TEXT_POINTER: out.add ( L"char *" ); return;
		case kind::WTEXT_POINTER: out.add ( L"wchar_t *" ); return;
		case kind::FUNCTION:
		case kind::VTABLE: out.add ( L"void *" ); return;

		case kind::POINTER:

			if ( item.target >= 0 && item.target < m.classes.count ( ) )
				out.add ( m.classes [ static_cast < size_t > ( item.target ) ].name.get ( ) ).add ( L" *" );
			else
				out.add ( L"void *" );

			return;

		case kind::INSTANCE:

			if ( item.target >= 0 && item.target < m.classes.count ( ) )
				out.add ( m.classes [ static_cast < size_t > ( item.target ) ].name.get ( ) );

			return;

		case kind::ARRAY: {

			node inner;

			inner.type = item.element;
			inner.target = item.target;
			plain_type ( m, inner, out );
			out.add ( L"[" ).number ( item.length > 0 ? item.length : 1 ).add ( L"]" );

			return;

		}

		default:
			out.add ( L"char[" ).number ( fixed_size ( item.type, 8 ) ).add ( L"]" );
			return;

	}

}

bool fitting::needs_math_types ( const model& m ) {

	for ( const klass& owner : m.classes ) {

		for ( const node& item : owner.nodes ) {

			kind type = item.type == kind::ARRAY ? item.element : item.type;

			if ( type == kind::VEC2 || type == kind::VEC3 || type == kind::VEC4 || type == kind::MAT3 || type == kind::MAT4 )
				return true;

		}

	}

	return false;

}
