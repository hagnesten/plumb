#include "decompiler/managed/types/types.h"
#include "loader/clr/names/names.h"

const decompiler::managed::keyword_entry decompiler::managed::keywords [ 15 ] = {
	{ "Boolean", L"bool", value_kind::BOOL },
	{ "Char", L"char", value_kind::CHAR },
	{ "SByte", L"sbyte", value_kind::INT8 },
	{ "Byte", L"byte", value_kind::UINT8 },
	{ "Int16", L"short", value_kind::INT16 },
	{ "UInt16", L"ushort", value_kind::UINT16 },
	{ "Int32", L"int", value_kind::INT32 },
	{ "UInt32", L"uint", value_kind::UINT32 },
	{ "Int64", L"long", value_kind::INT64 },
	{ "UInt64", L"ulong", value_kind::UINT64 },
	{ "Single", L"float", value_kind::FLOAT32 },
	{ "Double", L"double", value_kind::FLOAT64 },
	{ "String", L"string", value_kind::STRING },
	{ "Object", L"object", value_kind::OBJECT },
	{ "Void", L"void", value_kind::NOTHING },
};

bool decompiler::managed::same_text_utf8 ( const char* a, const char* b ) {

	if ( !a || !b )
		return false;

	while ( *a && *a == *b ) {

		a++;
		b++;

	}

	return *a == *b;

}

bool decompiler::managed::starts_utf8 ( const char* text, const char* prefix ) {

	if ( !text )
		return false;

	for ( int32_t i = 0; prefix [ i ]; i++ ) {

		if ( text [ i ] != prefix [ i ] )
			return false;

	}

	return true;

}

uint32_t decompiler::managed::signature_token ( const sig_type& type ) {

	if ( type.at && type.at + 1 < type.end && ( *type.at == 0x11 || *type.at == 0x12 ) ) {

		const uint8_t* at = type.at + 1;
		bool ok = true;
		uint32_t token = coded_type ( loader::clr::compressed ( at, type.end, ok ) );

		return ok ? token : 0;

	}

	return type.at ? 0 : type.token;

}

bool decompiler::managed::constant_integer ( const loader::clr::model& source, uint32_t parent, int64_t& value ) {

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::CONSTANT ); r++ ) {

		if ( source.decode_coded ( loader::clr::coded::HAS_CONSTANT, source.cell ( loader::clr::table::CONSTANT, r, 1 ) ) != parent )
			continue;

		uint32_t kind = source.cell ( loader::clr::table::CONSTANT, r, 0 ) & 0xFF;
		const uint8_t* at = nullptr;
		uint32_t length = 0;
		uint64_t raw = 0;

		if ( kind < 0x02 || kind > 0x0B || !source.blob ( source.cell ( loader::clr::table::CONSTANT, r, 2 ), at, length ) )
			return false;

		for ( uint32_t k = 0; k < length && k < 8; k++ )
			raw |= static_cast < uint64_t > ( at [ k ] ) << ( k * 8 );

		switch ( kind ) {

			case 0x04:
				value = static_cast < int8_t > ( raw );
				break;

			case 0x06:
				value = static_cast < int16_t > ( raw );
				break;

			case 0x08:
				value = static_cast < int32_t > ( raw );
				break;

			default:
				value = static_cast < int64_t > ( raw );
				break;

		}

		return true;

	}

	return false;

}

bool decompiler::managed::enum_member ( const method_state& state, const sig_type& type, int64_t value, base::writer& out ) {

	uint32_t token = signature_token ( type );
	const loader::clr::model& source = *state.source;

	if ( ( token >> 24 ) != 0x02 )
		return false;

	int32_t owner = static_cast < int32_t > ( token & 0xFFFFFF ) - 1;

	for ( const loader::clr::field_info& item : source.fields ) {

		int64_t have = 0;

		if ( item.owner != owner || !( item.flags & 0x40 ) || !constant_integer ( source, 0x04000000u | item.row, have ) )
			continue;

		if ( have == value || static_cast < uint32_t > ( have ) == static_cast < uint32_t > ( value ) ) {

			token_text ( state, token, -1, out, false );
			out.add ( L'.' );
			loader::clr::put_utf8 ( out, source.string ( item.name ) );

			return true;

		}

	}

	return false;

}

uint32_t decompiler::managed::coded_type ( uint32_t value ) {

	uint32_t tag = value & 3;
	uint32_t kinds [ 3 ] = { 0x02, 0x01, 0x1B };

	return tag < 3 ? ( kinds [ tag ] << 24 ) | ( value >> 2 ) : 0;

}

bool decompiler::managed::skip_type ( const uint8_t*& at, const uint8_t* end, int32_t depth ) {

	bool ok = true;

	if ( at >= end || depth > 40 )
		return false;

	uint8_t kind = *at++;

	switch ( kind ) {

		case 0x0F:
		case 0x10:
		case 0x1D:
		case 0x45:
			return skip_type ( at, end, depth + 1 );

		case 0x11:
		case 0x12:
			loader::clr::compressed ( at, end, ok );
			return ok;

		case 0x13:
		case 0x1E:
			loader::clr::compressed ( at, end, ok );
			return ok;

		case 0x14: {

			if ( !skip_type ( at, end, depth + 1 ) )
				return false;

			loader::clr::compressed ( at, end, ok );

			uint32_t sizes = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i < sizes && ok; i++ )
				loader::clr::compressed ( at, end, ok );

			uint32_t bounds = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i < bounds && ok; i++ )
				loader::clr::compressed_signed ( at, end, ok );

			return ok;

		}

		case 0x15: {

			if ( !skip_type ( at, end, depth + 1 ) )
				return false;

			uint32_t count = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i < count && ok; i++ )
				ok = skip_type ( at, end, depth + 1 );

			return ok;

		}

		case 0x1B: {

			if ( at >= end )
				return false;

			uint8_t convention = *at++;

			if ( convention & 0x10 )
				loader::clr::compressed ( at, end, ok );

			uint32_t count = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i <= count && ok; i++ ) {

				if ( at < end && *at == 0x41 )
					at++;

				ok = skip_type ( at, end, depth + 1 );

			}

			return ok;

		}

		case 0x1F:
		case 0x20:
			loader::clr::compressed ( at, end, ok );
			return ok && skip_type ( at, end, depth + 1 );

		default:
			return kind <= 0x1C || kind == 0x41;

	}

}

decompiler::managed::value_kind decompiler::managed::named_kind ( const loader::clr::model& source, uint32_t token, bool value_type ) {

	const char* space = type_space ( source, token );
	const char* name = type_simple ( source, token );

	if ( same_text_utf8 ( space, "System" ) ) {

		for ( const keyword_entry& item : keywords ) {

			if ( same_text_utf8 ( name, item.name ) )
				return item.kind;

		}

		if ( same_text_utf8 ( name, "IntPtr" ) )
			return value_kind::NATIVE;

		if ( same_text_utf8 ( name, "UIntPtr" ) )
			return value_kind::UNATIVE;

	}

	if ( value_type )
		return value_kind::VALUE;

	if ( ( token >> 24 ) == 0x02 ) {

		uint32_t row = token & 0xFFFFFF;

		if ( row && row <= static_cast < uint32_t > ( source.types.count ( ) ) ) {

			uint32_t extends = coded_type ( source.types [ row - 1 ].extends );

			if ( extends && ( type_is ( source, extends, "System", "ValueType" ) || type_is ( source, extends, "System", "Enum" ) ) )
				return value_kind::VALUE;

		}

	}

	return value_kind::CLASS;

}

decompiler::managed::value_kind decompiler::managed::resolve_kind ( const method_state& state, const uint8_t* at, const uint8_t* end, int32_t context, int32_t depth ) {

	bool ok = true;

	if ( !at || at >= end || depth > 24 )
		return value_kind::UNKNOWN;

	uint8_t kind = *at++;

	switch ( kind ) {

		case 0x01:
			return value_kind::NOTHING;

		case 0x02:
			return value_kind::BOOL;

		case 0x03:
			return value_kind::CHAR;

		case 0x04:
			return value_kind::INT8;

		case 0x05:
			return value_kind::UINT8;

		case 0x06:
			return value_kind::INT16;

		case 0x07:
			return value_kind::UINT16;

		case 0x08:
			return value_kind::INT32;

		case 0x09:
			return value_kind::UINT32;

		case 0x0A:
			return value_kind::INT64;

		case 0x0B:
			return value_kind::UINT64;

		case 0x0C:
			return value_kind::FLOAT32;

		case 0x0D:
			return value_kind::FLOAT64;

		case 0x0E:
			return value_kind::STRING;

		case 0x0F:
		case 0x1B:
			return value_kind::POINTER;

		case 0x10:
			return value_kind::BYREF;

		case 0x16:
			return value_kind::TYPED_REFERENCE;

		case 0x18:
			return value_kind::NATIVE;

		case 0x19:
			return value_kind::UNATIVE;

		case 0x1C:
			return value_kind::OBJECT;

		case 0x14:
		case 0x1D:
			return value_kind::ARRAY;

		case 0x11:
		case 0x12: {

			uint32_t token = coded_type ( loader::clr::compressed ( at, end, ok ) );

			return ok && token ? named_kind ( *state.source, token, kind == 0x11 ) : value_kind::UNKNOWN;

		}

		case 0x15:
			return at < end && *at == 0x11 ? value_kind::VALUE : value_kind::CLASS;

		case 0x13:
		case 0x1E: {

			uint32_t number = loader::clr::compressed ( at, end, ok );

			if ( !ok || context < 0 || context >= state.contexts.count ( ) )
				return value_kind::GENERIC;

			const generic_args& args = state.contexts [ static_cast < size_t > ( context ) ];

			if ( kind == 0x13 && number < static_cast < uint32_t > ( args.type_count ) )
				return resolve_kind ( state, args.type_args [ number ], args.type_ends [ number ], args.parent, depth + 1 );

			if ( kind == 0x1E && number < static_cast < uint32_t > ( args.method_count ) )
				return resolve_kind ( state, args.method_args [ number ], args.method_ends [ number ], args.parent, depth + 1 );

			return value_kind::GENERIC;

		}

		case 0x1F:
		case 0x20:
			loader::clr::compressed ( at, end, ok );
			return resolve_kind ( state, at, end, context, depth + 1 );

		case 0x45:
			return resolve_kind ( state, at, end, context, depth + 1 );

		default:
			return value_kind::UNKNOWN;

	}

}

decompiler::managed::sig_type decompiler::managed::read_type ( const method_state& state, const uint8_t*& at, const uint8_t* end, int32_t context ) {

	sig_type made;
	const uint8_t* start = at;

	if ( !skip_type ( at, end, 0 ) ) {

		at = end;

		return made;

	}

	made.at = start;
	made.end = at;
	made.context = context;
	made.kind = resolve_kind ( state, start, at, context, 0 );

	return made;

}

decompiler::managed::sig_type decompiler::managed::token_type ( const method_state& state, uint32_t token, int32_t context ) {

	sig_type made;
	uint32_t table = token >> 24;

	if ( table == 0x1B ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( state.source->blob ( state.source->cell ( loader::clr::table::TYPE_SPEC, token & 0xFFFFFF, 0 ), at, length ) && length ) {

			const uint8_t* end = at + length;

			return read_type ( state, at, end, context );

		}

		return made;

	}

	if ( table == 0x01 || table == 0x02 ) {

		made.token = token;
		made.kind = named_kind ( *state.source, token, false );

	}

	return made;

}

decompiler::managed::sig_type decompiler::managed::element_type ( const method_state& state, const sig_type& array ) {

	if ( !array.at || array.at >= array.end || ( *array.at != 0x1D && *array.at != 0x14 ) )
		return sig_type ( );

	const uint8_t* at = array.at + 1;

	return read_type ( state, at, array.end, array.context );

}

decompiler::managed::sig_type decompiler::managed::pointed_type ( const method_state& state, const sig_type& pointer ) {

	if ( !pointer.at || pointer.at >= pointer.end || ( *pointer.at != 0x0F && *pointer.at != 0x10 ) )
		return sig_type ( );

	const uint8_t* at = pointer.at + 1;

	return read_type ( state, at, pointer.end, pointer.context );

}

bool decompiler::managed::read_shape_at ( const method_state& state, const uint8_t* at, const uint8_t* end, int32_t context, method_shape& out ) {

	bool ok = true;

	out = method_shape ( );

	if ( !at || at >= end )
		return false;

	uint8_t convention = *at++;

	out.has_this = ( convention & 0x20 ) != 0;
	out.explicit_this = ( convention & 0x40 ) != 0;
	out.vararg = ( convention & 0x0F ) == 5;

	if ( convention & 0x10 )
		out.generic_count = loader::clr::compressed ( at, end, ok );

	uint32_t count = loader::clr::compressed ( at, end, ok );

	if ( !ok )
		return false;

	out.result = read_type ( state, at, end, context );

	if ( !out.result.at )
		return false;

	for ( uint32_t i = 0; i < count && i < 64; i++ ) {

		if ( at < end && *at == 0x41 )
			break;

		out.params [ i ] = read_type ( state, at, end, context );

		if ( !out.params [ i ].at )
			return false;

		out.count++;

	}

	out.ok = true;

	return true;

}

bool decompiler::managed::read_shape ( const method_state& state, uint32_t blob, int32_t context, method_shape& out ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	out = method_shape ( );

	if ( !state.source->blob ( blob, at, length ) || !length )
		return false;

	return read_shape_at ( state, at, at + length, context, out );

}

bool decompiler::managed::field_type ( const method_state& state, uint32_t blob, int32_t context, sig_type& out ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	out = sig_type ( );

	if ( !state.source->blob ( blob, at, length ) || length < 2 || *at != 0x06 )
		return false;

	const uint8_t* end = at + length;

	at++;

	while ( at < end && ( *at == 0x1F || *at == 0x20 ) ) {

		bool ok = true;

		at++;
		loader::clr::compressed ( at, end, ok );

	}

	out = read_type ( state, at, end, context );

	return out.at != nullptr;

}

const wchar_t* decompiler::managed::keyword_name ( value_kind kind ) {

	switch ( kind ) {

		case value_kind::NOTHING:
			return L"void";

		case value_kind::BOOL:
			return L"bool";

		case value_kind::CHAR:
			return L"char";

		case value_kind::INT8:
			return L"sbyte";

		case value_kind::UINT8:
			return L"byte";

		case value_kind::INT16:
			return L"short";

		case value_kind::UINT16:
			return L"ushort";

		case value_kind::INT32:
			return L"int";

		case value_kind::UINT32:
			return L"uint";

		case value_kind::INT64:
			return L"long";

		case value_kind::UINT64:
			return L"ulong";

		case value_kind::FLOAT32:
			return L"float";

		case value_kind::FLOAT64:
			return L"double";

		case value_kind::NATIVE:
			return L"IntPtr";

		case value_kind::UNATIVE:
			return L"UIntPtr";

		case value_kind::STRING:
			return L"string";

		case value_kind::TYPED_REFERENCE:
			return L"TypedReference";

		default:
			return L"object";

	}

}

const char* decompiler::managed::type_space ( const loader::clr::model& source, uint32_t token ) {

	uint32_t row = token & 0xFFFFFF;

	if ( ( token >> 24 ) == 0x02 && row && row <= static_cast < uint32_t > ( source.types.count ( ) ) ) {

		while ( source.types [ row - 1 ].enclosing >= 0 )
			row = static_cast < uint32_t > ( source.types [ row - 1 ].enclosing + 1 );

		return source.string ( source.types [ row - 1 ].space );

	}

	if ( ( token >> 24 ) == 0x01 ) {

		for ( int32_t guard = 0; guard < 16; guard++ ) {

			uint32_t parent = source.decode_coded ( loader::clr::coded::RESOLUTION_SCOPE, source.cell ( loader::clr::table::TYPE_REF, row, 0 ) );

			if ( ( parent >> 24 ) != 0x01 )
				break;

			row = parent & 0xFFFFFF;

		}

		return source.string ( source.cell ( loader::clr::table::TYPE_REF, row, 2 ) );

	}

	return "";

}

const char* decompiler::managed::type_simple ( const loader::clr::model& source, uint32_t token ) {

	uint32_t row = token & 0xFFFFFF;

	if ( ( token >> 24 ) == 0x02 && row && row <= static_cast < uint32_t > ( source.types.count ( ) ) )
		return source.string ( source.types [ row - 1 ].name );

	if ( ( token >> 24 ) == 0x01 )
		return source.string ( source.cell ( loader::clr::table::TYPE_REF, row, 1 ) );

	return "";

}

bool decompiler::managed::type_is ( const loader::clr::model& source, uint32_t token, const char* space, const char* name ) {

	if ( ( token >> 24 ) == 0x1B ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;
		bool ok = true;

		if ( !source.blob ( source.cell ( loader::clr::table::TYPE_SPEC, token & 0xFFFFFF, 0 ), at, length ) || length < 2 || *at != 0x15 )
			return false;

		const uint8_t* end = at + length;

		at += 2;
		token = coded_type ( loader::clr::compressed ( at, end, ok ) );

		if ( !ok )
			return false;

	}

	return same_text_utf8 ( type_space ( source, token ), space ) && same_text_utf8 ( type_simple ( source, token ), name );

}

void decompiler::managed::put_trimmed ( base::writer& out, const char* name ) {

	char cut [ 512 ];
	int32_t i = 0;

	for ( ; name [ i ] && i < 511; i++ ) {

		if ( name [ i ] == '`' && name [ i + 1 ] >= '0' && name [ i + 1 ] <= '9' )
			break;

		cut [ i ] = name [ i ];

	}

	cut [ i ] = 0;
	loader::clr::put_utf8 ( out, cut );

}

void decompiler::managed::plain_name ( const loader::clr::model& source, uint32_t token, base::writer& out ) {

	uint32_t chain [ 16 ];
	int32_t depth = 0;
	uint32_t row = token & 0xFFFFFF;

	if ( ( token >> 24 ) == 0x02 ) {

		while ( row && row <= static_cast < uint32_t > ( source.types.count ( ) ) && depth < 16 ) {

			chain [ depth++ ] = row;

			int32_t outer = source.types [ row - 1 ].enclosing;

			row = outer >= 0 ? static_cast < uint32_t > ( outer + 1 ) : 0;

		}

		for ( int32_t i = depth - 1; i >= 0; i-- ) {

			if ( i != depth - 1 )
				out.add ( L'.' );

			put_trimmed ( out, source.string ( source.types [ chain [ i ] - 1 ].name ) );

		}

		return;

	}

	if ( ( token >> 24 ) == 0x01 ) {

		while ( row && row <= source.rows ( loader::clr::table::TYPE_REF ) && depth < 16 ) {

			chain [ depth++ ] = row;

			uint32_t parent = source.decode_coded ( loader::clr::coded::RESOLUTION_SCOPE, source.cell ( loader::clr::table::TYPE_REF, row, 0 ) );

			if ( ( parent >> 24 ) != 0x01 )
				break;

			row = parent & 0xFFFFFF;

		}

		for ( int32_t i = depth - 1; i >= 0; i-- ) {

			if ( i != depth - 1 )
				out.add ( L'.' );

			put_trimmed ( out, source.string ( source.cell ( loader::clr::table::TYPE_REF, chain [ i ], 1 ) ) );

		}

		return;

	}

	out.add ( L"?" );

}

void decompiler::managed::token_text ( const method_state& state, uint32_t token, int32_t context, base::writer& out, bool generic_params ) {

	const loader::clr::model& source = *state.source;

	if ( ( token >> 24 ) == 0x1B ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( source.blob ( source.cell ( loader::clr::table::TYPE_SPEC, token & 0xFFFFFF, 0 ), at, length ) && length ) {

			sig_text ( state, at, at + length, context, out, 0 );

			return;

		}

		out.add ( L"?" );

		return;

	}

	if ( same_text_utf8 ( type_space ( source, token ), "System" ) ) {

		const char* name = type_simple ( source, token );

		for ( const keyword_entry& item : keywords ) {

			if ( same_text_utf8 ( name, item.name ) ) {

				out.add ( item.keyword );

				return;

			}

		}

	}

	plain_name ( source, token, out );

	if ( generic_params && ( token >> 24 ) == 0x02 )
		generic_list ( source, token, out );

}

void decompiler::managed::sig_text ( const method_state& state, const uint8_t*& at, const uint8_t* end, int32_t context, base::writer& out, int32_t depth ) {

	bool ok = true;

	if ( !at || at >= end || depth > 24 || out.size ( ) > base::writer::capacity - 64 ) {

		at = end;
		out.add ( L"?" );

		return;

	}

	uint8_t kind = *at++;

	switch ( kind ) {

		case 0x01:
		case 0x02:
		case 0x03:
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		case 0x08:
		case 0x09:
		case 0x0A:
		case 0x0B:
		case 0x0C:
		case 0x0D:
		case 0x0E:
		case 0x16:
		case 0x18:
		case 0x19:
		case 0x1C: {

			const uint8_t one [ 1 ] = { kind };

			out.add ( keyword_name ( resolve_kind ( state, one, one + 1, context, 0 ) ) );

			return;

		}

		case 0x0F:
			sig_text ( state, at, end, context, out, depth + 1 );
			out.add ( L'*' );
			return;

		case 0x10:
			out.add ( L"ref " );
			sig_text ( state, at, end, context, out, depth + 1 );
			return;

		case 0x11:
		case 0x12: {

			uint32_t token = coded_type ( loader::clr::compressed ( at, end, ok ) );

			if ( !ok || !token ) {

				out.add ( L"?" );

				return;

			}

			token_text ( state, token, context, out, false );

			return;

		}

		case 0x13:
		case 0x1E: {

			uint32_t number = loader::clr::compressed ( at, end, ok );

			if ( context >= 0 && context < state.contexts.count ( ) ) {

				const generic_args& args = state.contexts [ static_cast < size_t > ( context ) ];

				if ( kind == 0x13 && number < static_cast < uint32_t > ( args.type_count ) ) {

					const uint8_t* inner = args.type_args [ number ];

					sig_text ( state, inner, args.type_ends [ number ], args.parent, out, depth + 1 );

					return;

				}

				if ( kind == 0x1E && number < static_cast < uint32_t > ( args.method_count ) ) {

					const uint8_t* inner = args.method_args [ number ];

					sig_text ( state, inner, args.method_ends [ number ], args.parent, out, depth + 1 );

					return;

				}

			}

			generic_name ( state, kind == 0x1E, number, out );

			return;

		}

		case 0x14: {

			sig_text ( state, at, end, context, out, depth + 1 );

			uint32_t rank = loader::clr::compressed ( at, end, ok );
			uint32_t sizes = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i < sizes && ok; i++ )
				loader::clr::compressed ( at, end, ok );

			uint32_t bounds = loader::clr::compressed ( at, end, ok );

			for ( uint32_t i = 0; i < bounds && ok; i++ )
				loader::clr::compressed_signed ( at, end, ok );

			out.add ( L'[' );

			for ( uint32_t i = 1; i < rank && i < 32; i++ )
				out.add ( L',' );

			out.add ( L']' );

			return;

		}

		case 0x15: {

			const uint8_t* head = at;

			if ( at + 1 < end && ( *at == 0x11 || *at == 0x12 ) ) {

				const uint8_t* probe = at + 1;
				uint32_t token = coded_type ( loader::clr::compressed ( probe, end, ok ) );

				if ( ok && type_is ( *state.source, token, "System", "Nullable`1" ) ) {

					at = probe;
					loader::clr::compressed ( at, end, ok );
					sig_text ( state, at, end, context, out, depth + 1 );
					out.add ( L'?' );

					return;

				}

			}

			at = head;

			if ( at >= end || ( *at != 0x11 && *at != 0x12 ) ) {

				at = end;
				out.add ( L"?" );

				return;

			}

			at++;

			uint32_t token = coded_type ( loader::clr::compressed ( at, end, ok ) );
			uint32_t count = loader::clr::compressed ( at, end, ok );
			const uint8_t* args [ 16 ];
			int32_t listed = 0;

			for ( uint32_t i = 0; i < count && ok && at < end; i++ ) {

				if ( listed < 16 )
					args [ listed++ ] = at;

				ok = skip_type ( at, end, 0 );

			}

			instance_text ( state, token, args, end, listed, context, out, depth );

			return;

		}

		case 0x1B:
			at--;
			skip_type ( at, end, 0 );
			out.add ( L"IntPtr" );
			return;

		case 0x1D:
			sig_text ( state, at, end, context, out, depth + 1 );
			out.add ( L"[]" );
			return;

		case 0x1F:
		case 0x20:
			loader::clr::compressed ( at, end, ok );
			sig_text ( state, at, end, context, out, depth + 1 );
			return;

		case 0x45:
			sig_text ( state, at, end, context, out, depth + 1 );
			return;

		default:
			at = end;
			out.add ( L"?" );
			return;

	}

}

void decompiler::managed::instance_text ( const method_state& state, uint32_t token, const uint8_t* const* args, const uint8_t* end, int32_t count, int32_t context, base::writer& out, int32_t depth ) {

	const loader::clr::model& source = *state.source;
	const char* names [ 16 ];
	int32_t levels = 0;
	uint32_t row = token & 0xFFFFFF;

	if ( ( token >> 24 ) == 0x02 ) {

		while ( row && row <= static_cast < uint32_t > ( source.types.count ( ) ) && levels < 16 ) {

			names [ levels++ ] = source.string ( source.types [ row - 1 ].name );

			int32_t outer = source.types [ row - 1 ].enclosing;

			row = outer >= 0 ? static_cast < uint32_t > ( outer + 1 ) : 0;

		}

	} else if ( ( token >> 24 ) == 0x01 ) {

		while ( row && row <= source.rows ( loader::clr::table::TYPE_REF ) && levels < 16 ) {

			names [ levels++ ] = source.string ( source.cell ( loader::clr::table::TYPE_REF, row, 1 ) );

			uint32_t parent = source.decode_coded ( loader::clr::coded::RESOLUTION_SCOPE, source.cell ( loader::clr::table::TYPE_REF, row, 0 ) );

			row = ( parent >> 24 ) == 0x01 ? parent & 0xFFFFFF : 0;

		}

	}

	int32_t used = 0;

	auto put_args = [ & ] ( int32_t take ) {

		out.add ( L'<' );

		for ( int32_t i = 0; i < take && used < count; i++ ) {

			const uint8_t* at = args [ used++ ];

			if ( i )
				out.add ( L", " );

			sig_text ( state, at, end, context, out, depth + 1 );

		}

		out.add ( L'>' );

	};

	if ( !levels ) {

		token_text ( state, token, context, out, false );

		if ( count )
			put_args ( count );

		return;

	}

	for ( int32_t i = levels - 1; i >= 0; i-- ) {

		const char* name = names [ i ];
		int32_t arity = 0;

		if ( i != levels - 1 )
			out.add ( L'.' );

		put_trimmed ( out, name );

		for ( int32_t k = 0; name [ k ]; k++ ) {

			if ( name [ k ] == '`' ) {

				for ( int32_t d = k + 1; name [ d ] >= '0' && name [ d ] <= '9'; d++ )
					arity = arity * 10 + ( name [ d ] - '0' );

				break;

			}

		}

		if ( i == 0 && used + arity < count )
			arity = count - used;

		if ( arity > 0 )
			put_args ( arity );

	}

}

void decompiler::managed::type_text ( const method_state& state, const sig_type& type, base::writer& out ) {

	if ( type.at ) {

		const uint8_t* at = type.at;

		sig_text ( state, at, type.end, type.context, out, 0 );

		return;

	}

	if ( type.token ) {

		token_text ( state, type.token, type.context, out, true );

		return;

	}

	out.add ( keyword_name ( type.kind ) );

}

void decompiler::managed::generic_name ( const method_state& state, bool method, uint32_t number, base::writer& out ) {

	const loader::clr::model& source = *state.source;
	uint32_t owner = 0;

	if ( method && state.method >= 0 )
		owner = 0x06000000u | static_cast < uint32_t > ( state.method + 1 );
	else if ( !method && state.owner >= 0 )
		owner = 0x02000000u | static_cast < uint32_t > ( state.owner + 1 );

	for ( uint32_t r = 1; owner && r <= source.rows ( loader::clr::table::GENERIC_PARAM ); r++ ) {

		uint32_t holder = source.decode_coded ( loader::clr::coded::TYPE_OR_METHOD_DEF, source.cell ( loader::clr::table::GENERIC_PARAM, r, 2 ) );

		if ( holder == owner && source.cell ( loader::clr::table::GENERIC_PARAM, r, 0 ) == number ) {

			loader::clr::put_utf8 ( out, source.string ( source.cell ( loader::clr::table::GENERIC_PARAM, r, 3 ) ) );

			return;

		}

	}

	out.add ( method ? L"M" : L"T" ).number ( number );

}

int32_t decompiler::managed::generic_count ( const loader::clr::model& source, uint32_t owner ) {

	int32_t count = 0;

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::GENERIC_PARAM ); r++ ) {

		if ( source.decode_coded ( loader::clr::coded::TYPE_OR_METHOD_DEF, source.cell ( loader::clr::table::GENERIC_PARAM, r, 2 ) ) == owner )
			count++;

	}

	return count;

}

void decompiler::managed::generic_list ( const loader::clr::model& source, uint32_t owner, base::writer& out ) {

	int32_t count = generic_count ( source, owner );

	if ( !count )
		return;

	out.add ( L'<' );

	for ( int32_t n = 0; n < count; n++ ) {

		if ( n )
			out.add ( L", " );

		bool found = false;

		for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::GENERIC_PARAM ) && !found; r++ ) {

			if ( source.decode_coded ( loader::clr::coded::TYPE_OR_METHOD_DEF, source.cell ( loader::clr::table::GENERIC_PARAM, r, 2 ) ) == owner && source.cell ( loader::clr::table::GENERIC_PARAM, r, 0 ) == static_cast < uint32_t > ( n ) ) {

				loader::clr::put_utf8 ( out, source.string ( source.cell ( loader::clr::table::GENERIC_PARAM, r, 3 ) ) );
				found = true;

			}

		}

		if ( !found )
			out.add ( L"T" ).number ( n );

	}

	out.add ( L'>' );

}

bool decompiler::managed::param_name ( const loader::clr::model& source, int32_t method, int32_t sequence, base::writer& out ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return false;

	uint32_t row = static_cast < uint32_t > ( method + 1 );
	uint32_t first = source.cell ( loader::clr::table::METHOD_DEF, row, 5 );
	uint32_t last = row < source.rows ( loader::clr::table::METHOD_DEF ) ? source.cell ( loader::clr::table::METHOD_DEF, row + 1, 5 ) : source.rows ( loader::clr::table::PARAM ) + 1;

	for ( uint32_t r = first; r && r < last && r <= source.rows ( loader::clr::table::PARAM ); r++ ) {

		if ( static_cast < int32_t > ( source.cell ( loader::clr::table::PARAM, r, 1 ) ) != sequence )
			continue;

		const char* name = source.string ( source.cell ( loader::clr::table::PARAM, r, 2 ) );

		if ( !name [ 0 ] )
			return false;

		loader::clr::put_utf8 ( out, name );

		return true;

	}

	return false;

}

uint32_t decompiler::managed::param_flags ( const loader::clr::model& source, int32_t method, int32_t sequence ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return 0;

	uint32_t row = static_cast < uint32_t > ( method + 1 );
	uint32_t first = source.cell ( loader::clr::table::METHOD_DEF, row, 5 );
	uint32_t last = row < source.rows ( loader::clr::table::METHOD_DEF ) ? source.cell ( loader::clr::table::METHOD_DEF, row + 1, 5 ) : source.rows ( loader::clr::table::PARAM ) + 1;

	for ( uint32_t r = first; r && r < last && r <= source.rows ( loader::clr::table::PARAM ); r++ ) {

		if ( static_cast < int32_t > ( source.cell ( loader::clr::table::PARAM, r, 1 ) ) == sequence )
			return source.cell ( loader::clr::table::PARAM, r, 0 );

	}

	return 0;

}

int32_t decompiler::managed::make_context ( method_state& state, const uint8_t* type_at, const uint8_t* type_end, const uint8_t* method_at, const uint8_t* method_end, int32_t parent ) {

	generic_args made;
	bool ok = true;

	made.parent = parent;

	if ( type_at && type_at < type_end && *type_at == 0x15 ) {

		const uint8_t* at = type_at + 1;

		if ( skip_type ( at, type_end, 0 ) ) {

			uint32_t count = loader::clr::compressed ( at, type_end, ok );

			for ( uint32_t i = 0; i < count && ok && i < 16; i++ ) {

				made.type_args [ i ] = at;
				ok = skip_type ( at, type_end, 0 );
				made.type_ends [ i ] = at;
				made.type_count++;

			}

		}

	}

	if ( method_at && method_at < method_end && *method_at == 0x0A ) {

		const uint8_t* at = method_at + 1;
		uint32_t count = loader::clr::compressed ( at, method_end, ok );

		for ( uint32_t i = 0; i < count && ok && i < 16; i++ ) {

			made.method_args [ i ] = at;
			ok = skip_type ( at, method_end, 0 );
			made.method_ends [ i ] = at;
			made.method_count++;

		}

	}

	if ( !made.type_count && !made.method_count )
		return parent;

	state.contexts.push ( made );

	return state.contexts.count ( ) - 1;

}
