#include "loader/clr/names/names.h"
#include "loader/clr/references/references.h"

const wchar_t* const loader::clr::primitive_names [ 0x1D ] = {
	nullptr, L"void", L"bool", L"char", L"int8", L"uint8", L"int16", L"uint16", L"int32", L"uint32", L"int64", L"uint64", L"float32", L"float64", L"string",
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, L"typedref", nullptr, L"native int", L"native uint", nullptr, nullptr, L"object"
};

const uint32_t loader::clr::coded_kinds [ 4 ] = { 0x02, 0x01, 0x1B, 0x00 };

const wchar_t* const loader::clr::access_names [ 8 ] = { L"privatescope", L"private", L"famandassem", L"assembly", L"family", L"famorassem", L"public", L"" };

uint32_t loader::clr::table_of ( uint32_t token ) {

	return token >> 24;

}

uint32_t loader::clr::row_of ( uint32_t token ) {

	return token & 0xFFFFFF;

}

uint32_t loader::clr::encoded_token ( uint32_t value ) {

	uint32_t tag = value & 3;

	return tag < 3 ? ( coded_kinds [ tag ] << 24 ) | ( value >> 2 ) : 0;

}

int32_t loader::clr::field_owner ( const model& source, uint32_t row ) {

	int32_t low = 0;
	int32_t high = source.types.count ( ) - 1;
	int32_t found = -1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( source.types [ static_cast < size_t > ( middle ) ].first_field <= row ) {

			found = middle;
			low = middle + 1;

		} else
			high = middle - 1;

	}

	while ( found >= 0 && found + 1 < source.types.count ( ) && source.types [ static_cast < size_t > ( found + 1 ) ].first_field == source.types [ static_cast < size_t > ( found ) ].first_field && source.types [ static_cast < size_t > ( found ) ].field_end <= row )
		found++;

	return found >= 0 && row < source.types [ static_cast < size_t > ( found ) ].field_end ? found : -1;

}

void loader::clr::put_utf8 ( base::writer& out, const char* text ) {

	const uint8_t* at = reinterpret_cast < const uint8_t* > ( text );

	while ( at && *at && out.size ( ) < base::writer::capacity - 2 ) {

		uint32_t value = *at++;

		if ( value >= 0xC0 && value < 0xE0 && ( *at & 0xC0 ) == 0x80 ) {

			value = ( ( value & 0x1F ) << 6 ) | ( *at++ & 0x3F );

		} else if ( value >= 0xE0 && value < 0xF0 && ( at [ 0 ] & 0xC0 ) == 0x80 && ( at [ 1 ] & 0xC0 ) == 0x80 ) {

			value = ( ( value & 0x0F ) << 12 ) | ( ( at [ 0 ] & 0x3F ) << 6 ) | ( at [ 1 ] & 0x3F );
			at += 2;

		} else if ( value >= 0xF0 && ( at [ 0 ] & 0xC0 ) == 0x80 && ( at [ 1 ] & 0xC0 ) == 0x80 && ( at [ 2 ] & 0xC0 ) == 0x80 ) {

			value = ( ( value & 0x07 ) << 18 ) | ( ( at [ 0 ] & 0x3F ) << 12 ) | ( ( at [ 1 ] & 0x3F ) << 6 ) | ( at [ 2 ] & 0x3F );
			at += 3;

			if ( value >= 0x10000 ) {

				value -= 0x10000;
				out.add ( static_cast < wchar_t > ( 0xD800 + ( value >> 10 ) ) );
				value = 0xDC00 + ( value & 0x3FF );

			}

		} else if ( value >= 0x80 )
			value = L'?';

		out.add ( static_cast < wchar_t > ( value ) );

	}

}

void loader::clr::type_def_name ( const model& source, uint32_t row, base::writer& out ) {

	uint32_t chain [ 16 ];
	int32_t depth = 0;

	while ( row && row <= static_cast < uint32_t > ( source.types.count ( ) ) && depth < 16 ) {

		chain [ depth++ ] = row;

		int32_t outer = source.types [ static_cast < size_t > ( row - 1 ) ].enclosing;

		row = outer >= 0 ? static_cast < uint32_t > ( outer + 1 ) : 0;

	}

	for ( int32_t i = depth - 1; i >= 0; i-- ) {

		const type_info& item = source.types [ static_cast < size_t > ( chain [ i ] - 1 ) ];
		const char* space = source.string ( item.space );

		if ( i != depth - 1 )
			out.add ( L'/' );
		else if ( space [ 0 ] ) {

			put_utf8 ( out, space );
			out.add ( L'.' );

		}

		put_utf8 ( out, source.string ( item.name ) );

	}

}

void loader::clr::type_ref_name ( const model& source, uint32_t row, base::writer& out, bool scope ) {

	uint32_t chain [ 16 ];
	int32_t depth = 0;
	uint32_t outer = 0;

	while ( row && row <= source.rows ( table::TYPE_REF ) && depth < 16 ) {

		chain [ depth++ ] = row;

		uint32_t parent = source.decode_coded ( coded::RESOLUTION_SCOPE, source.cell ( table::TYPE_REF, row, 0 ) );

		if ( table_of ( parent ) != static_cast < uint32_t > ( table::TYPE_REF ) ) {

			outer = parent;

			break;

		}

		row = row_of ( parent );

	}

	if ( scope && outer ) {

		if ( table_of ( outer ) == static_cast < uint32_t > ( table::ASSEMBLY_REF ) ) {

			out.add ( L'[' );
			put_utf8 ( out, source.string ( source.cell ( table::ASSEMBLY_REF, row_of ( outer ), 6 ) ) );
			out.add ( L']' );

		} else if ( table_of ( outer ) == static_cast < uint32_t > ( table::MODULE_REF ) ) {

			out.add ( L"[.module " );
			put_utf8 ( out, source.string ( source.cell ( table::MODULE_REF, row_of ( outer ), 0 ) ) );
			out.add ( L']' );

		}

	}

	for ( int32_t i = depth - 1; i >= 0; i-- ) {

		const char* space = source.string ( source.cell ( table::TYPE_REF, chain [ i ], 2 ) );

		if ( i != depth - 1 )
			out.add ( L'/' );
		else if ( space [ 0 ] ) {

			put_utf8 ( out, space );
			out.add ( L'.' );

		}

		put_utf8 ( out, source.string ( source.cell ( table::TYPE_REF, chain [ i ], 1 ) ) );

	}

}

loader::clr::generic_scope loader::clr::method_scope ( const model& source, int32_t method ) {

	generic_scope made;

	if ( method < 0 || method >= source.methods.count ( ) )
		return made;

	made.method_model = &source;
	made.method_owner = 0x06000000u | static_cast < uint32_t > ( method + 1 );

	int32_t owner = source.methods [ static_cast < size_t > ( method ) ].owner;

	if ( owner >= 0 ) {

		made.type_model = &source;
		made.type_owner = 0x02000000u | static_cast < uint32_t > ( owner + 1 );

	}

	return made;

}

loader::clr::generic_scope loader::clr::type_scope ( const model& source, int32_t type ) {

	generic_scope made;

	if ( type >= 0 && type < source.types.count ( ) ) {

		made.type_model = &source;
		made.type_owner = 0x02000000u | static_cast < uint32_t > ( type + 1 );

	}

	return made;

}

loader::clr::generic_scope loader::clr::member_scope ( const model& source, uint32_t token ) {

	generic_scope made;

	if ( table_of ( token ) == 0x2B )
		token = source.decode_coded ( coded::METHOD_DEF_OR_REF, source.cell ( table::METHOD_SPEC, row_of ( token ), 0 ) );

	if ( table_of ( token ) == 0x06 )
		return method_scope ( source, source.method_row ( row_of ( token ) ) );

	if ( table_of ( token ) == 0x04 )
		return type_scope ( source, field_owner ( source, row_of ( token ) ) );

	if ( table_of ( token ) != 0x0A )
		return made;

	uint32_t parent = source.decode_coded ( coded::MEMBER_REF_PARENT, source.cell ( table::MEMBER_REF, row_of ( token ), 0 ) );

	if ( table_of ( parent ) == 0x06 )
		return method_scope ( source, source.method_row ( row_of ( parent ) ) );

	const uint8_t* at = nullptr;
	uint32_t length = 0;
	bool type_vars = false;
	bool method_vars = false;

	if ( source.blob ( source.cell ( table::MEMBER_REF, row_of ( token ), 2 ), at, length ) ) {

		for ( uint32_t i = 0; i < length; i++ ) {

			type_vars = type_vars || at [ i ] == 0x13;
			method_vars = method_vars || at [ i ] == 0x1E;

		}

	}

	type_handle handle = type_vars ? resolve_type ( source, parent, 0 ) : type_handle ( );

	if ( handle.owner ) {

		made.type_model = handle.owner;
		made.type_owner = 0x02000000u | static_cast < uint32_t > ( handle.type + 1 );

	}

	const model* owner = nullptr;
	int32_t method = method_vars ? resolve_method ( source, token, owner ) : -1;

	if ( method >= 0 && owner ) {

		made.method_model = owner;
		made.method_owner = 0x06000000u | static_cast < uint32_t > ( method + 1 );

	}

	return made;

}

bool loader::clr::generic_param_name ( const model& source, uint32_t owner, uint32_t number, base::writer& out ) {

	for ( uint32_t r = 1; owner && r <= source.rows ( table::GENERIC_PARAM ); r++ ) {

		if ( source.cell ( table::GENERIC_PARAM, r, 0 ) != number || source.decode_coded ( coded::TYPE_OR_METHOD_DEF, source.cell ( table::GENERIC_PARAM, r, 2 ) ) != owner )
			continue;

		const char* name = source.string ( source.cell ( table::GENERIC_PARAM, r, 3 ) );

		if ( !name [ 0 ] )
			return false;

		put_utf8 ( out, name );

		return true;

	}

	return false;

}

void loader::clr::type_token_name ( const model& source, uint32_t token, base::writer& out, int32_t depth, const generic_scope* scope ) {

	switch ( table_of ( token ) ) {

		case 0x02:
			type_def_name ( source, row_of ( token ), out );
			break;

		case 0x01:
			type_ref_name ( source, row_of ( token ), out, true );
			break;

		case 0x1B: {

			const uint8_t* at = nullptr;
			uint32_t length = 0;

			if ( depth < 24 && source.blob ( source.cell ( table::TYPE_SPEC, row_of ( token ), 0 ), at, length ) && type_signature ( source, at, at + length, out, depth + 1, scope ) )
				break;

			out.add ( L"typespec" );

			break;

		}

		default:
			out.add ( L"?" );
			break;

	}

}

bool loader::clr::type_signature ( const model& source, const uint8_t*& at, const uint8_t* end, base::writer& out, int32_t depth, const generic_scope* scope ) {

	bool ok = true;

	if ( at >= end || depth > 32 )
		return false;

	uint8_t kind = *at++;

	if ( kind < 0x1D && primitive_names [ kind ] ) {

		out.add ( primitive_names [ kind ] );

		return true;

	}

	switch ( kind ) {

		case 0x0F:

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			out.add ( L'*' );

			return true;

		case 0x10:

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			out.add ( L'&' );

			return true;

		case 0x11:
		case 0x12: {

			uint32_t token = encoded_token ( compressed ( at, end, ok ) );

			if ( !ok || !token )
				return false;

			out.add ( kind == 0x11 ? L"valuetype " : L"class " );
			type_token_name ( source, token, out, depth + 1, scope );

			return true;

		}

		case 0x13:
		case 0x1E: {

			uint32_t number = compressed ( at, end, ok );
			const model* owner_model = scope ? ( kind == 0x13 ? scope->type_model : scope->method_model ) : nullptr;
			uint32_t owner = scope ? ( kind == 0x13 ? scope->type_owner : scope->method_owner ) : 0;

			if ( owner_model && generic_param_name ( *owner_model, owner, number, out ) )
				return ok;

			out.add ( kind == 0x13 ? L"!" : L"!!" ).number ( number );

			return ok;

		}

		case 0x14: {

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			uint32_t rank = compressed ( at, end, ok );
			uint32_t sizes = compressed ( at, end, ok );

			for ( uint32_t i = 0; i < sizes && ok; i++ )
				compressed ( at, end, ok );

			uint32_t bounds = compressed ( at, end, ok );

			for ( uint32_t i = 0; i < bounds && ok; i++ )
				compressed_signed ( at, end, ok );

			out.add ( L'[' );

			for ( uint32_t i = 1; i < rank && i < 32; i++ )
				out.add ( L',' );

			out.add ( L']' );

			return ok;

		}

		case 0x15: {

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			uint32_t count = compressed ( at, end, ok );

			out.add ( L'<' );

			for ( uint32_t i = 0; i < count && ok; i++ ) {

				if ( i )
					out.add ( L"," );

				ok = type_signature ( source, at, end, out, depth + 1, scope );

			}

			out.add ( L'>' );

			return ok;

		}

		case 0x1B:
			out.add ( L"method " );
			return method_signature ( source, at, end, L"*", out, depth + 1, scope );

		case 0x1D:

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			out.add ( L"[]" );

			return true;

		case 0x1F:
		case 0x20: {

			uint32_t token = encoded_token ( compressed ( at, end, ok ) );

			if ( !ok || !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			out.add ( kind == 0x1F ? L" modreq(" : L" modopt(" );
			type_token_name ( source, token, out, depth + 1, scope );
			out.add ( L')' );

			return true;

		}

		case 0x41:
			out.add ( L"..." );
			return true;

		case 0x45:

			if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
				return false;

			out.add ( L" pinned" );

			return true;

		default:
			return false;

	}

}

bool loader::clr::method_signature ( const model& source, const uint8_t*& at, const uint8_t* end, const wchar_t* name, base::writer& out, int32_t depth, const generic_scope* scope ) {

	bool ok = true;

	if ( at >= end )
		return false;

	uint8_t convention = *at++;

	if ( convention & 0x10 )
		compressed ( at, end, ok );

	uint32_t count = compressed ( at, end, ok );

	if ( !ok )
		return false;

	if ( convention & 0x20 )
		out.add ( L"instance " );

	if ( convention & 0x40 )
		out.add ( L"explicit " );

	switch ( convention & 0x0F ) {

		case 1:
			out.add ( L"unmanaged cdecl " );
			break;

		case 2:
			out.add ( L"unmanaged stdcall " );
			break;

		case 3:
			out.add ( L"unmanaged thiscall " );
			break;

		case 4:
			out.add ( L"unmanaged fastcall " );
			break;

		case 5:
			out.add ( L"vararg " );
			break;

		default:
			break;

	}

	if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
		return false;

	if ( name ) {

		out.add ( L' ' );
		out.add ( name );

	}

	out.add ( L'(' );

	for ( uint32_t i = 0; i < count && i < 256; i++ ) {

		if ( i )
			out.add ( L", " );

		if ( at < end && *at == 0x41 ) {

			at++;
			out.add ( L"..., " );

		}

		if ( !type_signature ( source, at, end, out, depth + 1, scope ) )
			return false;

	}

	out.add ( L')' );

	return true;

}

bool loader::clr::blob_type ( const model& source, uint32_t index, base::writer& out, const generic_scope* scope ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( !source.blob ( index, at, length ) || !length )
		return false;

	const uint8_t* end = at + length;

	if ( *at == 0x06 ) {

		at++;

		return type_signature ( source, at, end, out, 0, scope );

	}

	return false;

}

void loader::clr::member_name ( const model& source, uint32_t token, base::writer& out, const generic_scope* caller ) {

	base::writer name;
	uint32_t signature = 0;
	uint32_t row = row_of ( token );
	generic_scope own = member_scope ( source, token );

	switch ( table_of ( token ) ) {

		case 0x06: {

			int32_t index = source.method_row ( row );

			if ( index < 0 )
				break;

			method_title ( source, index, name );
			signature = source.methods [ static_cast < size_t > ( index ) ].signature;

			break;

		}

		case 0x04: {

			int32_t owner = field_owner ( source, row );

			if ( owner >= 0 ) {

				type_def_name ( source, static_cast < uint32_t > ( owner + 1 ), name );
				name.add ( L"::" );

			}

			put_utf8 ( name, source.string ( source.cell ( table::FIELD, row, 1 ) ) );
			signature = source.cell ( table::FIELD, row, 2 );

			break;

		}

		case 0x0A: {

			uint32_t parent = source.decode_coded ( coded::MEMBER_REF_PARENT, source.cell ( table::MEMBER_REF, row, 0 ) );

			if ( table_of ( parent ) == 0x06 ) {

				int32_t index = source.method_row ( row_of ( parent ) );

				if ( index >= 0 && source.methods [ static_cast < size_t > ( index ) ].owner >= 0 )
					type_def_name ( source, static_cast < uint32_t > ( source.methods [ static_cast < size_t > ( index ) ].owner + 1 ), name );

			} else if ( table_of ( parent ) == 0x1A ) {

				name.add ( L"[.module " );
				put_utf8 ( name, source.string ( source.cell ( table::MODULE_REF, row_of ( parent ), 0 ) ) );
				name.add ( L']' );

			} else if ( parent )
				type_token_name ( source, parent, name, 0, caller );

			name.add ( L"::" );
			put_utf8 ( name, source.string ( source.cell ( table::MEMBER_REF, row, 1 ) ) );
			signature = source.cell ( table::MEMBER_REF, row, 2 );

			break;

		}

		case 0x2B: {

			uint32_t method = source.decode_coded ( coded::METHOD_DEF_OR_REF, source.cell ( table::METHOD_SPEC, row, 0 ) );
			const uint8_t* at = nullptr;
			uint32_t length = 0;
			base::writer inner;
			base::writer arguments;

			if ( !method || table_of ( method ) == 0x2B )
				break;

			if ( source.blob ( source.cell ( table::METHOD_SPEC, row, 1 ), at, length ) && length && *at == 0x0A ) {

				const uint8_t* end = at + length;
				bool ok = true;

				at++;

				uint32_t count = compressed ( at, end, ok );

				arguments.add ( L'<' );

				for ( uint32_t i = 0; i < count && ok; i++ ) {

					if ( i )
						arguments.add ( L"," );

					ok = type_signature ( source, at, end, arguments, 0, caller );

				}

				arguments.add ( L'>' );

			}

			if ( table_of ( method ) == 0x06 ) {

				int32_t index = source.method_row ( row_of ( method ) );

				if ( index < 0 )
					break;

				method_title ( source, index, name );
				signature = source.methods [ static_cast < size_t > ( index ) ].signature;

			} else {

				uint32_t parent = source.decode_coded ( coded::MEMBER_REF_PARENT, source.cell ( table::MEMBER_REF, row_of ( method ), 0 ) );

				if ( parent && table_of ( parent ) != 0x06 && table_of ( parent ) != 0x1A )
					type_token_name ( source, parent, name, 0, caller );

				name.add ( L"::" );
				put_utf8 ( name, source.string ( source.cell ( table::MEMBER_REF, row_of ( method ), 1 ) ) );
				signature = source.cell ( table::MEMBER_REF, row_of ( method ), 2 );

			}

			name.add ( arguments.text ( ) );

			break;

		}

		default:
			out.add ( L"0x" ).hex ( token, 8 );
			return;

	}

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( !source.blob ( signature, at, length ) || !length ) {

		out.add ( name.text ( ) );

		return;

	}

	const uint8_t* end = at + length;
	base::writer text;
	bool ok = false;

	if ( *at == 0x06 ) {

		at++;
		ok = type_signature ( source, at, end, text, 0, &own );

		if ( ok )
			text.add ( L' ' ).add ( name.text ( ) );

	} else
		ok = method_signature ( source, at, end, name.text ( ), text, 0, &own );

	out.add ( ok ? text.text ( ) : name.text ( ) );

}

void loader::clr::token_text ( const model& source, uint32_t token, base::writer& out, const generic_scope* caller ) {

	switch ( table_of ( token ) ) {

		case 0x01:
		case 0x02:
		case 0x1B:
			type_token_name ( source, token, out, 0, caller );
			break;

		case 0x04:
			out.add ( L"field " );
			member_name ( source, token, out, caller );
			break;

		case 0x06:
		case 0x2B:
			out.add ( L"method " );
			member_name ( source, token, out, caller );
			break;

		case 0x0A: {

			const uint8_t* at = nullptr;
			uint32_t length = 0;
			bool field = source.blob ( source.cell ( table::MEMBER_REF, row_of ( token ), 2 ), at, length ) && length && *at == 0x06;

			out.add ( field ? L"field " : L"method " );
			member_name ( source, token, out, caller );

			break;

		}

		case 0x11: {

			const uint8_t* at = nullptr;
			uint32_t length = 0;

			if ( source.blob ( source.cell ( table::STANDALONE_SIG, row_of ( token ), 0 ), at, length ) && length && method_signature ( source, at, at + length, nullptr, out, 0, caller ) )
				break;

			out.add ( L"0x" ).hex ( token, 8 );

			break;

		}

		case 0x70:
			string_text ( source, token, out, 400 );
			break;

		default:
			out.add ( L"0x" ).hex ( token, 8 );
			break;

	}

}

void loader::clr::string_text ( const model& source, uint32_t token, base::writer& out, int32_t limit ) {

	const uint8_t* chars = nullptr;
	uint32_t count = 0;

	if ( !source.user_string ( row_of ( token ), chars, count ) ) {

		out.add ( L"0x" ).hex ( token, 8 );

		return;

	}

	out.add ( L'"' );

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( out.size ( ) >= limit || out.size ( ) > base::writer::capacity - 12 ) {

			out.add ( L"..." );

			break;

		}

		wchar_t c = static_cast < wchar_t > ( chars [ i * 2 ] | ( chars [ i * 2 + 1 ] << 8 ) );

		switch ( c ) {

			case L'"':
				out.add ( L"\\\"" );
				break;

			case L'\\':
				out.add ( L"\\\\" );
				break;

			case L'\n':
				out.add ( L"\\n" );
				break;

			case L'\r':
				out.add ( L"\\r" );
				break;

			case L'\t':
				out.add ( L"\\t" );
				break;

			case 0:
				out.add ( L"\\0" );
				break;

			default:

				if ( c < 0x20 || ( c >= 0x7F && c < 0xA0 ) || ( c >= 0xD800 && c < 0xE000 ) )
					out.add ( L"\\u" ).hex ( c, 4 );
				else
					out.add ( c );

				break;

		}

	}

	out.add ( L'"' );

}

void loader::clr::method_title ( const model& source, int32_t index, base::writer& out ) {

	if ( index < 0 || index >= source.methods.count ( ) )
		return;

	const method_info& item = source.methods [ static_cast < size_t > ( index ) ];

	if ( item.owner >= 0 ) {

		type_def_name ( source, static_cast < uint32_t > ( item.owner + 1 ), out );
		out.add ( L"::" );

	}

	put_utf8 ( out, source.string ( item.name ) );

}

void loader::clr::flags_text ( uint32_t flags, base::writer& out ) {

	out.add ( access_names [ flags & 7 ] );

	if ( flags & 0x10 )
		out.add ( L" static" );

	if ( flags & 0x20 )
		out.add ( L" final" );

	if ( flags & 0x40 )
		out.add ( L" virtual" );

	if ( flags & 0x400 )
		out.add ( L" abstract" );

	if ( flags & 0x2000 )
		out.add ( L" pinvokeimpl" );

}

void loader::clr::method_header ( const model& source, int32_t index, base::writer& out ) {

	if ( index < 0 || index >= source.methods.count ( ) )
		return;

	const method_info& item = source.methods [ static_cast < size_t > ( index ) ];
	base::writer title;
	const uint8_t* at = nullptr;
	uint32_t length = 0;
	base::writer shape;

	generic_scope scope = method_scope ( source, index );

	method_title ( source, index, title );
	flags_text ( item.flags, out );
	out.add ( L' ' );

	if ( source.blob ( item.signature, at, length ) && length && method_signature ( source, at, at + length, title.text ( ), shape, 0, &scope ) )
		out.add ( shape.text ( ) );
	else
		out.add ( title.text ( ) );

}

void loader::clr::field_text ( const model& source, int32_t index, base::writer& out ) {

	if ( index < 0 || index >= source.fields.count ( ) )
		return;

	const field_info& item = source.fields [ static_cast < size_t > ( index ) ];

	generic_scope scope = type_scope ( source, item.owner );

	if ( item.flags & 0x10 )
		out.add ( L"static " );

	if ( blob_type ( source, item.signature, out, &scope ) )
		out.add ( L' ' );

	put_utf8 ( out, source.string ( item.name ) );

}

void loader::clr::property_text ( const model& source, int32_t index, base::writer& out ) {

	if ( index < 0 || index >= source.properties.count ( ) )
		return;

	const property_info& item = source.properties [ static_cast < size_t > ( index ) ];
	const uint8_t* at = nullptr;
	uint32_t length = 0;
	base::writer name;

	put_utf8 ( name, source.string ( item.name ) );

	if ( !source.blob ( item.signature, at, length ) || !length || ( *at & 0x0F ) != 0x08 ) {

		out.add ( name.text ( ) );

		return;

	}

	const uint8_t* end = at + length;
	bool ok = true;
	bool instance = ( *at & 0x20 ) != 0;

	at++;

	uint32_t count = compressed ( at, end, ok );

	generic_scope scope = type_scope ( source, item.owner );

	if ( instance )
		out.add ( L"instance " );

	if ( !ok || !type_signature ( source, at, end, out, 0, &scope ) ) {

		out.add ( name.text ( ) );

		return;

	}

	out.add ( L' ' ).add ( name.text ( ) );

	if ( !count )
		return;

	out.add ( L'(' );

	for ( uint32_t i = 0; i < count && i < 64; i++ ) {

		if ( i )
			out.add ( L", " );

		if ( !type_signature ( source, at, end, out, 0, &scope ) )
			break;

	}

	out.add ( L')' );

}

void loader::clr::event_text ( const model& source, int32_t index, base::writer& out ) {

	if ( index < 0 || index >= source.events.count ( ) )
		return;

	const event_info& item = source.events [ static_cast < size_t > ( index ) ];

	if ( item.type ) {

		type_token_name ( source, item.type, out, 0 );
		out.add ( L' ' );

	}

	put_utf8 ( out, source.string ( item.name ) );

}

void loader::clr::locals_text ( const model& source, uint32_t token, base::writer& out, const generic_scope* scope ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( table_of ( token ) != 0x11 || !source.blob ( source.cell ( table::STANDALONE_SIG, row_of ( token ), 0 ), at, length ) || !length || *at != 0x07 )
		return;

	const uint8_t* end = at + length;
	bool ok = true;

	at++;

	uint32_t count = compressed ( at, end, ok );

	for ( uint32_t i = 0; i < count && ok && i < 512; i++ ) {

		if ( i )
			out.add ( L", " );

		ok = type_signature ( source, at, end, out, 0, scope );

	}

}

void loader::clr::clause_text ( const model& source, const clause& item, base::writer& out ) {

	switch ( item.flags & 7 ) {

		case CLAUSE_FILTER:
			out.add ( L"filter" );
			break;

		case CLAUSE_FINALLY:
			out.add ( L"finally" );
			break;

		case CLAUSE_FAULT:
			out.add ( L"fault" );
			break;

		default:
			out.add ( L"catch " );
			type_token_name ( source, item.extra, out, 0 );
			break;

	}

}
