#include "decompiler/java/types/types.h"
#include "base/strings/strings.h"

decompiler::java::java_type decompiler::java::primitive_type ( wchar_t code ) {

	switch ( code ) {

		case L'Z':
			return kind_type ( type_kind::BOOLEAN );

		case L'B':
			return kind_type ( type_kind::BYTE );

		case L'C':
			return kind_type ( type_kind::CHAR );

		case L'S':
			return kind_type ( type_kind::SHORT );

		case L'I':
			return kind_type ( type_kind::INT );

		case L'J':
			return kind_type ( type_kind::LONG );

		case L'F':
			return kind_type ( type_kind::FLOAT );

		case L'D':
			return kind_type ( type_kind::DOUBLE );

		case L'V':
			return kind_type ( type_kind::VOID );

		default:
			return kind_type ( type_kind::UNKNOWN );

	}

}

decompiler::java::java_type decompiler::java::parse_type ( method_state& state, const wchar_t*& at, const wchar_t* end ) {

	int32_t dims = 0;

	while ( at < end && *at == L'[' ) {

		dims++;
		at++;

	}

	if ( at >= end )
		return kind_type ( type_kind::UNKNOWN );

	java_type made;

	if ( *at == L'L' ) {

		const wchar_t* start = ++at;

		while ( at < end && *at != L';' )
			at++;

		base::writer name;

		for ( const wchar_t* c = start; c < at; c++ )
			name.add ( *c == L'/' ? L'.' : *c );

		if ( at < end )
			at++;

		made.kind = type_kind::OBJECT;
		made.name = add_text ( state, name.text ( ) );

	} else
		made = primitive_type ( *at++ );

	made.dims = static_cast < uint8_t > ( dims );

	return made;

}

bool decompiler::java::parse_method ( method_state& state, const wchar_t* text, method_shape& out ) {

	out.params.clear ( );
	out.ok = false;

	if ( !text || *text != L'(' )
		return false;

	const wchar_t* end = text;

	while ( *end )
		end++;

	const wchar_t* at = text + 1;

	while ( at < end && *at != L')' ) {

		const wchar_t* before = at;

		out.params.push ( parse_type ( state, at, end ) );

		if ( at == before )
			return false;

	}

	if ( at >= end )
		return false;

	at++;
	out.result = parse_type ( state, at, end );
	out.ok = true;

	return true;

}

void decompiler::java::put_simple_name ( const wchar_t* name, int32_t length, base::writer& out ) {

	int32_t start = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( name [ i ] == L'.' || name [ i ] == L'/' )
			start = i + 1;

	}

	for ( int32_t i = start; i < length; i++ ) {

		wchar_t c = name [ i ];

		if ( c == L'$' && i + 1 < length && !( name [ i + 1 ] >= L'0' && name [ i + 1 ] <= L'9' ) && i > start && name [ i + 1 ] != L'$' )
			c = L'.';

		out.add ( c );

	}

}

void decompiler::java::simple_name ( const wchar_t* name, base::writer& out ) {

	int32_t length = 0;

	while ( name && name [ length ] )
		length++;

	put_simple_name ( name, length, out );

}

decompiler::java::java_type decompiler::java::signature_type ( method_state& state, const wchar_t*& at, const wchar_t* end, base::writer& out ) {

	int32_t dims = 0;

	while ( at < end && *at == L'[' ) {

		dims++;
		at++;

	}

	java_type made;

	if ( at >= end )
		return made;

	if ( *at == L'T' ) {

		const wchar_t* start = ++at;

		while ( at < end && *at != L';' )
			at++;

		for ( const wchar_t* c = start; c < at; c++ )
			out.add ( *c );

		if ( at < end )
			at++;

		made.kind = type_kind::OBJECT;
		made.name = add_text ( state, L"java.lang.Object" );

	} else if ( *at == L'L' ) {

		base::writer full;
		const wchar_t* segment = at + 1;

		at++;

		while ( at < end && *at != L';' ) {

			if ( *at == L'/' ) {

				full.add ( L'.' );
				at++;
				segment = at;

				continue;

			}

			if ( *at == L'<' ) {

				if ( segment )
					put_simple_name ( segment, static_cast < int32_t > ( at - segment ), out );

				out.add ( L'<' );
				at++;

				for ( int32_t i = 0; at < end && *at != L'>' && i < 64; i++ ) {

					if ( i )
						out.add ( L", " );

					if ( *at == L'*' ) {

						out.add ( L'?' );
						at++;

						continue;

					}

					if ( *at == L'+' || *at == L'-' ) {

						out.add ( *at == L'+' ? L"? extends " : L"? super " );
						at++;

					}

					signature_type ( state, at, end, out );

				}

				out.add ( L'>' );

				if ( at < end )
					at++;

				segment = nullptr;

				continue;

			}

			if ( *at == L'.' ) {

				if ( segment )
					put_simple_name ( segment, static_cast < int32_t > ( at - segment ), out );

				out.add ( L'.' );
				full.add ( L'$' );
				segment = at + 1;
				at++;

				continue;

			}

			full.add ( *at );
			at++;

		}

		if ( segment && segment < at )
			put_simple_name ( segment, static_cast < int32_t > ( at - segment ), out );

		if ( at < end )
			at++;

		made.kind = type_kind::OBJECT;
		made.name = add_text ( state, full.text ( ) );

	} else {

		made = primitive_type ( *at++ );

		switch ( made.kind ) {

			case type_kind::BOOLEAN:
				out.add ( L"boolean" );
				break;

			case type_kind::BYTE:
				out.add ( L"byte" );
				break;

			case type_kind::CHAR:
				out.add ( L"char" );
				break;

			case type_kind::SHORT:
				out.add ( L"short" );
				break;

			case type_kind::INT:
				out.add ( L"int" );
				break;

			case type_kind::LONG:
				out.add ( L"long" );
				break;

			case type_kind::FLOAT:
				out.add ( L"float" );
				break;

			case type_kind::DOUBLE:
				out.add ( L"double" );
				break;

			case type_kind::VOID:
				out.add ( L"void" );
				break;

			default:
				break;

		}

	}

	for ( int32_t i = 0; i < dims; i++ )
		out.add ( L"[]" );

	made.dims = static_cast < uint8_t > ( dims );

	return made;

}

void decompiler::java::type_parameters ( method_state& state, const wchar_t*& at, const wchar_t* end, base::writer& out ) {

	if ( at >= end || *at != L'<' )
		return;

	at++;
	out.add ( L'<' );

	for ( int32_t i = 0; at < end && *at != L'>' && i < 64; i++ ) {

		if ( i )
			out.add ( L", " );

		while ( at < end && *at != L':' )
			out.add ( *at++ );

		int32_t bounds = 0;

		while ( at < end && *at == L':' ) {

			at++;

			if ( at < end && *at == L':' )
				continue;

			base::writer bound;

			signature_type ( state, at, end, bound );

			if ( bound.size ( ) && !base::same_text ( bound.text ( ), L"Object" ) ) {

				out.add ( bounds ? L" & " : L" extends " ).add ( bound.text ( ) );
				bounds++;

			}

		}

	}

	if ( at < end )
		at++;

	out.add ( L'>' );

}

bool decompiler::java::parse_signature ( method_state& state, const wchar_t* text, method_shape& out ) {

	out.params.clear ( );
	out.ok = false;
	out.type_params = -1;

	if ( !text )
		return false;

	const wchar_t* end = text;

	while ( *end )
		end++;

	const wchar_t* at = text;

	if ( *at == L'<' ) {

		base::writer shown;

		type_parameters ( state, at, end, shown );
		out.type_params = add_text ( state, shown.text ( ) );

	}

	if ( at >= end || *at != L'(' )
		return false;

	at++;

	while ( at < end && *at != L')' ) {

		base::writer shown;
		const wchar_t* before = at;
		java_type made = signature_type ( state, at, end, shown );

		if ( at == before )
			return false;

		made.generic = add_text ( state, shown.text ( ) );
		out.params.push ( made );

	}

	if ( at >= end )
		return false;

	at++;

	base::writer shown;

	out.result = signature_type ( state, at, end, shown );
	out.result.generic = add_text ( state, shown.text ( ) );
	out.ok = true;

	return true;

}

void decompiler::java::erased_text ( const method_state& state, const java_type& type, base::writer& out ) {

	switch ( type.kind ) {

		case type_kind::VOID:
			out.add ( L"void" );
			break;

		case type_kind::BOOLEAN:
			out.add ( L"boolean" );
			break;

		case type_kind::BYTE:
			out.add ( L"byte" );
			break;

		case type_kind::CHAR:
			out.add ( L"char" );
			break;

		case type_kind::SHORT:
			out.add ( L"short" );
			break;

		case type_kind::INT:
			out.add ( L"int" );
			break;

		case type_kind::LONG:
			out.add ( L"long" );
			break;

		case type_kind::FLOAT:
			out.add ( L"float" );
			break;

		case type_kind::DOUBLE:
			out.add ( L"double" );
			break;

		case type_kind::OBJECT:
			simple_name ( text_at ( state, type.name ), out );
			break;

		default:
			out.add ( L"Object" );
			break;

	}

	for ( int32_t i = 0; i < type.dims; i++ )
		out.add ( L"[]" );

}

void decompiler::java::type_text ( const method_state& state, const java_type& type, base::writer& out ) {

	if ( type.generic >= 0 && text_at ( state, type.generic ) [ 0 ] ) {

		out.add ( text_at ( state, type.generic ) );

		return;

	}

	erased_text ( state, type, out );

}

void decompiler::java::base_name ( const method_state& state, const java_type& type, base::writer& out ) {

	if ( type.dims ) {

		java_type inner = type;

		inner.dims = 0;
		inner.generic = -1;

		if ( inner.kind == type_kind::OBJECT ) {

			base::writer part;

			base_name ( state, inner, part );
			out.add ( part.text ( ) ).add ( L"Arr" );

			return;

		}

		switch ( inner.kind ) {

			case type_kind::BOOLEAN:
				out.add ( L"zArr" );
				return;

			case type_kind::BYTE:
				out.add ( L"bArr" );
				return;

			case type_kind::CHAR:
				out.add ( L"cArr" );
				return;

			case type_kind::SHORT:
				out.add ( L"sArr" );
				return;

			case type_kind::LONG:
				out.add ( L"jArr" );
				return;

			case type_kind::FLOAT:
				out.add ( L"fArr" );
				return;

			case type_kind::DOUBLE:
				out.add ( L"dArr" );
				return;

			default:
				out.add ( L"iArr" );
				return;

		}

	}

	switch ( type.kind ) {

		case type_kind::BOOLEAN:
			out.add ( L"z" );
			return;

		case type_kind::BYTE:
			out.add ( L"b" );
			return;

		case type_kind::CHAR:
			out.add ( L"c" );
			return;

		case type_kind::SHORT:
			out.add ( L"s" );
			return;

		case type_kind::INT:
			out.add ( L"i" );
			return;

		case type_kind::LONG:
			out.add ( L"j" );
			return;

		case type_kind::FLOAT:
			out.add ( L"f" );
			return;

		case type_kind::DOUBLE:
			out.add ( L"d" );
			return;

		case type_kind::OBJECT:
			break;

		default:
			out.add ( L"obj" );
			return;

	}

	if ( is_string ( state, type ) ) {

		out.add ( L"str" );

		return;

	}

	if ( is_object_class ( state, type ) ) {

		out.add ( L"obj" );

		return;

	}

	base::writer shown;

	simple_name ( text_at ( state, type.name ), shown );

	const wchar_t* text = shown.text ( );
	int32_t start = 0;

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( text [ i ] == L'.' || text [ i ] == L'$' )
			start = i + 1;

	}

	if ( !text [ start ] || ( text [ start ] >= L'0' && text [ start ] <= L'9' ) ) {

		out.add ( L"obj" );

		return;

	}

	int32_t upper = 0;

	while ( text [ start + upper ] >= L'A' && text [ start + upper ] <= L'Z' )
		upper++;

	for ( int32_t i = start; text [ i ]; i++ ) {

		wchar_t c = text [ i ];
		bool lower = i - start < upper && ( i - start == 0 || i - start < upper - 1 || !text [ i + 1 ] );

		if ( lower && c >= L'A' && c <= L'Z' )
			c = static_cast < wchar_t > ( c + 32 );

		if ( ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_' )
			out.add ( c );

	}

	if ( !out.size ( ) )
		out.add ( L"obj" );

	const wchar_t* reserved [ ] = { L"int", L"long", L"short", L"byte", L"char", L"float", L"double", L"boolean", L"class", L"new", L"this", L"super", L"null", L"true", L"false", L"if", L"else", L"for", L"while", L"do", L"switch", L"case", L"default", L"return", L"try", L"catch", L"finally", L"throw", L"throws", L"void", L"static", L"final", L"public", L"private", L"protected", L"package", L"import", L"interface", L"enum", L"extends", L"implements", L"instanceof", L"break", L"continue", L"goto", L"const", L"native", L"abstract", L"synchronized", L"transient", L"volatile", L"assert", L"strictfp", L"var", L"string", L"object", L"integer" };

	for ( const wchar_t* word : reserved ) {

		const wchar_t* a = out.text ( );
		const wchar_t* b = word;

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( *a == *b ) {

			out.add ( L"Value" );

			return;

		}

	}

}

bool decompiler::java::is_class_named ( const method_state& state, const java_type& type, const wchar_t* name ) {

	return type.kind == type_kind::OBJECT && !type.dims && text_is ( state, type.name, name );

}

bool decompiler::java::is_object_class ( const method_state& state, const java_type& type ) {

	return is_class_named ( state, type, L"java.lang.Object" );

}

bool decompiler::java::is_string ( const method_state& state, const java_type& type ) {

	return is_class_named ( state, type, L"java.lang.String" );

}

decompiler::java::java_type decompiler::java::element_type ( const java_type& type ) {

	java_type made = type;

	made.generic = -1;

	if ( made.dims )
		made.dims--;
	else
		made = kind_type ( type_kind::UNKNOWN );

	return made;

}

decompiler::java::java_type decompiler::java::array_of ( const java_type& type, int32_t dims ) {

	java_type made = type;

	made.generic = -1;
	made.dims = static_cast < uint8_t > ( made.dims + dims );

	return made;

}

int32_t decompiler::java::type_rank ( const java_type& type ) {

	if ( type.dims )
		return 20;

	switch ( type.kind ) {

		case type_kind::UNKNOWN:
			return 0;

		case type_kind::NULL_TYPE:
			return 1;

		case type_kind::INT:
			return 2;

		case type_kind::BOOLEAN:
		case type_kind::BYTE:
		case type_kind::CHAR:
		case type_kind::SHORT:
			return 3;

		case type_kind::OBJECT:
			return 10;

		default:
			return 5;

	}

}

decompiler::java::java_type decompiler::java::merge_type ( const method_state& state, const java_type& a, const java_type& b ) {

	if ( a.kind == type_kind::UNKNOWN && !a.dims )
		return b;

	if ( b.kind == type_kind::UNKNOWN && !b.dims )
		return a;

	if ( same_type ( state, a, b ) )
		return a.generic >= 0 ? a : b;

	if ( is_reference ( a ) && is_reference ( b ) ) {

		if ( a.kind == type_kind::NULL_TYPE )
			return b;

		if ( b.kind == type_kind::NULL_TYPE )
			return a;

		if ( is_object_class ( state, a ) )
			return b;

		if ( is_object_class ( state, b ) )
			return a;

		return a;

	}

	if ( is_integral ( a ) && is_integral ( b ) )
		return type_rank ( a ) >= type_rank ( b ) ? a : b;

	return type_rank ( a ) >= type_rank ( b ) ? a : b;

}

bool decompiler::java::package_of ( const wchar_t* name, base::writer& out ) {

	int32_t last = -1;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {

		if ( name [ i ] == L'.' )
			last = i;

	}

	for ( int32_t i = 0; i < last; i++ )
		out.add ( name [ i ] );

	return last > 0;

}
