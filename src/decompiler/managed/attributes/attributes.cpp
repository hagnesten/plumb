#include "decompiler/managed/attributes/attributes.h"
#include "decompiler/managed/types/types.h"
#include "loader/clr/names/names.h"
#include "loader/clr/references/references.h"
#include "base/reals/reals.h"

const decompiler::managed::hidden_attribute decompiler::managed::hidden_attributes [ 19 ] = {
	{ "System.Runtime.CompilerServices", "CompilerGeneratedAttribute" },
	{ "System.Runtime.CompilerServices", "AsyncStateMachineAttribute" },
	{ "System.Runtime.CompilerServices", "IteratorStateMachineAttribute" },
	{ "System.Runtime.CompilerServices", "AsyncIteratorStateMachineAttribute" },
	{ "System.Runtime.CompilerServices", "ExtensionAttribute" },
	{ "System.Runtime.CompilerServices", "IsReadOnlyAttribute" },
	{ "System.Runtime.CompilerServices", "IsByRefLikeAttribute" },
	{ "System.Runtime.CompilerServices", "NullableAttribute" },
	{ "System.Runtime.CompilerServices", "NullableContextAttribute" },
	{ "System.Runtime.CompilerServices", "RefSafetyRulesAttribute" },
	{ "System.Runtime.CompilerServices", "DynamicAttribute" },
	{ "System.Runtime.CompilerServices", "TupleElementNamesAttribute" },
	{ "System.Runtime.CompilerServices", "DecimalConstantAttribute" },
	{ "System.Runtime.CompilerServices", "IsUnmanagedAttribute" },
	{ "System.Diagnostics", "DebuggerHiddenAttribute" },
	{ "System.Diagnostics", "DebuggerStepThroughAttribute" },
	{ "System", "ParamArrayAttribute" },
	{ "System.Reflection", "DefaultMemberAttribute" },
	{ "Microsoft.CodeAnalysis", "EmbeddedAttribute" },
};

uint32_t decompiler::managed::attribute_type ( const loader::clr::model& source, uint32_t constructor ) {

	if ( ( constructor >> 24 ) == 0x06 ) {

		int32_t index = source.method_row ( constructor & 0xFFFFFF );

		return index >= 0 && source.methods [ static_cast < size_t > ( index ) ].owner >= 0 ? 0x02000000u | static_cast < uint32_t > ( source.methods [ static_cast < size_t > ( index ) ].owner + 1 ) : 0;

	}

	if ( ( constructor >> 24 ) == 0x0A )
		return source.decode_coded ( loader::clr::coded::MEMBER_REF_PARENT, source.cell ( loader::clr::table::MEMBER_REF, constructor & 0xFFFFFF, 0 ) );

	return 0;

}

bool decompiler::managed::hidden_attribute_type ( const loader::clr::model& source, uint32_t type ) {

	for ( const hidden_attribute& item : hidden_attributes ) {

		if ( type_is ( source, type, item.space, item.name ) )
			return true;

	}

	return false;

}

uint32_t decompiler::managed::encode_parent ( uint32_t parent ) {

	const loader::clr::coded_family& family = loader::clr::families [ static_cast < uint32_t > ( loader::clr::coded::HAS_CUSTOM_ATTRIBUTE ) ];

	for ( uint32_t tag = 0; tag < family.count; tag++ ) {

		if ( family.tables [ tag ] == ( parent >> 24 ) )
			return ( ( parent & 0xFFFFFF ) << family.bits ) | tag;

	}

	return 0;

}

void decompiler::managed::collect_attributes ( const loader::clr::model& source, uint32_t parent, base::list < uint32_t >& out ) {

	out.clear ( );

	uint32_t wanted = encode_parent ( parent );
	uint32_t rows = source.rows ( loader::clr::table::CUSTOM_ATTRIBUTE );

	if ( !wanted || !rows )
		return;

	uint32_t low = 1;
	uint32_t high = rows + 1;

	while ( low < high ) {

		uint32_t middle = ( low + high ) / 2;

		if ( source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, middle, 0 ) < wanted )
			low = middle + 1;
		else
			high = middle;

	}

	bool sorted = true;

	for ( uint32_t r = low; r <= rows && source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 0 ) == wanted; r++ )
		out.push ( r );

	if ( !out.empty ( ) )
		return;

	for ( uint32_t r = 2; r <= rows && sorted; r++ )
		sorted = source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r - 1, 0 ) <= source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 0 );

	if ( sorted )
		return;

	for ( uint32_t r = 1; r <= rows; r++ ) {

		if ( source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 0 ) == wanted )
			out.push ( r );

	}

}

bool decompiler::managed::has_attribute ( const loader::clr::model& source, uint32_t parent, const char* space, const char* name ) {

	base::list < uint32_t > rows;

	collect_attributes ( source, parent, rows );

	for ( uint32_t r : rows ) {

		uint32_t constructor = source.decode_coded ( loader::clr::coded::CUSTOM_ATTRIBUTE_TYPE, source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 1 ) );

		if ( type_is ( source, attribute_type ( source, constructor ), space, name ) )
			return true;

	}

	return false;

}

int32_t decompiler::managed::attribute_argument_type ( const loader::clr::model& source, uint32_t parent, const char* space, const char* name ) {

	base::list < uint32_t > rows;

	collect_attributes ( source, parent, rows );

	for ( uint32_t r : rows ) {

		uint32_t constructor = source.decode_coded ( loader::clr::coded::CUSTOM_ATTRIBUTE_TYPE, source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 1 ) );
		attribute_reader reader;
		uint32_t length = 0;

		if ( !type_is ( source, attribute_type ( source, constructor ), space, name ) || !source.blob ( source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, r, 2 ), reader.at, length ) || length < 3 )
			continue;

		reader.end = reader.at + length;

		if ( read_u16 ( reader ) != 1 )
			continue;

		const uint8_t* text = nullptr;
		uint32_t count = 0;
		bool empty = false;

		if ( !read_text ( reader, text, count, empty ) || empty )
			continue;

		return type_named_in ( source, text, count );

	}

	return -1;

}

uint32_t decompiler::managed::read_u8 ( attribute_reader& reader ) {

	if ( reader.at + 1 > reader.end ) {

		reader.ok = false;

		return 0;

	}

	return *reader.at++;

}

uint32_t decompiler::managed::read_u16 ( attribute_reader& reader ) {

	uint32_t low = read_u8 ( reader );

	return low | ( read_u8 ( reader ) << 8 );

}

uint32_t decompiler::managed::read_u32 ( attribute_reader& reader ) {

	uint32_t low = read_u16 ( reader );

	return low | ( read_u16 ( reader ) << 16 );

}

uint64_t decompiler::managed::read_u64 ( attribute_reader& reader ) {

	uint64_t low = read_u32 ( reader );

	return low | ( static_cast < uint64_t > ( read_u32 ( reader ) ) << 32 );

}

bool decompiler::managed::read_text ( attribute_reader& reader, const uint8_t*& text, uint32_t& length, bool& empty ) {

	empty = false;
	text = nullptr;
	length = 0;

	if ( reader.at >= reader.end ) {

		reader.ok = false;

		return false;

	}

	if ( *reader.at == 0xFF ) {

		reader.at++;
		empty = true;

		return true;

	}

	length = loader::clr::compressed ( reader.at, reader.end, reader.ok );

	if ( !reader.ok || length > static_cast < uint32_t > ( reader.end - reader.at ) ) {

		reader.ok = false;

		return false;

	}

	text = reader.at;
	reader.at += length;

	return true;

}

void decompiler::managed::put_quoted ( base::writer& out, const uint8_t* text, uint32_t length ) {

	char buffer [ 1024 ];
	uint32_t used = 0;

	out.add ( L'"' );

	for ( uint32_t i = 0; i < length && used < 1000; i++ ) {

		char c = static_cast < char > ( text [ i ] );

		if ( c == '"' || c == '\\' ) {

			buffer [ used++ ] = '\\';
			buffer [ used++ ] = c;

		} else if ( c == '\n' ) {

			buffer [ used++ ] = '\\';
			buffer [ used++ ] = 'n';

		} else if ( c == '\r' ) {

			buffer [ used++ ] = '\\';
			buffer [ used++ ] = 'r';

		} else if ( c == '\t' ) {

			buffer [ used++ ] = '\\';
			buffer [ used++ ] = 't';

		} else
			buffer [ used++ ] = c;

	}

	buffer [ used ] = 0;
	loader::clr::put_utf8 ( out, buffer );
	out.add ( L'"' );

}

void decompiler::managed::put_type_name ( base::writer& out, const uint8_t* text, uint32_t length ) {

	char buffer [ 512 ];
	uint32_t used = 0;

	for ( uint32_t i = 0; i < length && used < 500 && text [ i ] != ','; i++ ) {

		char c = static_cast < char > ( text [ i ] );

		if ( c == '`' ) {

			while ( i + 1 < length && text [ i + 1 ] >= '0' && text [ i + 1 ] <= '9' )
				i++;

			continue;

		}

		buffer [ used++ ] = c == '+' ? '.' : c;

	}

	buffer [ used ] = 0;
	loader::clr::put_utf8 ( out, buffer );

}

int32_t decompiler::managed::type_named_in ( const loader::clr::model& source, const uint8_t* text, uint32_t length ) {

	uint32_t limit = 0;

	while ( limit < length && text [ limit ] != ',' )
		limit++;

	int32_t enclosing = -1;
	uint32_t start = 0;

	for ( int32_t level = 0; level < 16 && start < limit; level++ ) {

		uint32_t stop = start;

		while ( stop < limit && text [ stop ] != '+' )
			stop++;

		char space [ 512 ] = { };
		char name [ 512 ] = { };
		uint32_t name_start = start;

		if ( level == 0 ) {

			for ( uint32_t i = start; i < stop; i++ ) {

				if ( text [ i ] == '.' )
					name_start = i + 1;

			}

			for ( uint32_t i = start; i + 1 < name_start && i - start < 500; i++ )
				space [ i - start ] = static_cast < char > ( text [ i ] );

		}

		for ( uint32_t i = name_start; i < stop && i - name_start < 500; i++ )
			name [ i - name_start ] = static_cast < char > ( text [ i ] );

		enclosing = loader::clr::find_type_def ( source, space, name, enclosing );

		if ( enclosing < 0 )
			return -1;

		start = stop + 1;

	}

	return enclosing;

}

int32_t decompiler::managed::type_named ( const loader::clr::model& source, const uint8_t* text, uint32_t length, const loader::clr::model*& owner ) {

	owner = &source;

	int32_t found = type_named_in ( source, text, length );

	if ( found >= 0 )
		return found;

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::ASSEMBLY_REF ); r++ ) {

		const loader::clr::model* linked = loader::clr::linked_model ( source, r );

		if ( !linked || linked == &source )
			continue;

		found = type_named_in ( *linked, text, length );

		if ( found >= 0 ) {

			owner = linked;

			return found;

		}

	}

	owner = nullptr;

	return -1;

}

uint8_t decompiler::managed::enum_width ( const loader::clr::model& owner, int32_t type ) {

	for ( const loader::clr::field_info& item : owner.fields ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( item.owner != type || ( item.flags & 0x10 ) || !owner.blob ( item.signature, at, length ) || length < 2 || at [ 0 ] != 0x06 )
			continue;

		return at [ 1 ];

	}

	return 0x08;

}

void decompiler::managed::enum_value_text ( const loader::clr::model& owner, int32_t type, int64_t value, base::writer& out ) {

	base::writer name;

	put_trimmed ( name, owner.string ( owner.types [ static_cast < size_t > ( type ) ].name ) );

	uint64_t covered = 0;
	int32_t parts = 0;
	base::writer joined;

	for ( const loader::clr::field_info& item : owner.fields ) {

		int64_t have = 0;

		if ( item.owner != type || !( item.flags & 0x40 ) || !constant_integer ( owner, 0x04000000u | item.row, have ) )
			continue;

		if ( have == value ) {

			out.add ( name.text ( ) ).add ( L'.' );
			loader::clr::put_utf8 ( out, owner.string ( item.name ) );

			return;

		}

		uint64_t bits = static_cast < uint64_t > ( have );

		if ( bits && !( bits & ( bits - 1 ) ) && ( static_cast < uint64_t > ( value ) & bits ) && !( covered & bits ) ) {

			if ( parts++ )
				joined.add ( L" | " );

			joined.add ( name.text ( ) ).add ( L'.' );
			loader::clr::put_utf8 ( joined, owner.string ( item.name ) );
			covered |= bits;

		}

	}

	if ( parts > 1 && covered == static_cast < uint64_t > ( value ) ) {

		out.add ( joined.text ( ) );

		return;

	}

	out.add ( L'(' ).add ( name.text ( ) ).add ( L')' );
	put_integer ( out, value );

}

bool decompiler::managed::read_tag ( attribute_reader& reader, attribute_tag& out ) {

	bool empty = false;

	out = attribute_tag ( );
	out.tag = static_cast < uint8_t > ( read_u8 ( reader ) );

	if ( out.tag == 0x1D ) {

		out.element = static_cast < uint8_t > ( read_u8 ( reader ) );

		if ( out.element == 0x55 )
			read_text ( reader, out.type_name, out.type_length, empty );

	} else if ( out.tag == 0x55 )
		read_text ( reader, out.type_name, out.type_length, empty );

	return reader.ok;

}

bool decompiler::managed::print_scalar ( base::writer& out, attribute_reader& reader, uint8_t element ) {

	switch ( element ) {

		case 0x02:
			out.add ( read_u8 ( reader ) ? L"true" : L"false" );
			return reader.ok;

		case 0x03: {

			uint32_t c = read_u16 ( reader );

			out.add ( L'\'' );

			if ( c == '\'' || c == '\\' )
				out.add ( L'\\' ).add ( static_cast < wchar_t > ( c ) );
			else if ( c >= 0x20 && c < 0x7F )
				out.add ( static_cast < wchar_t > ( c ) );
			else
				out.add ( L"\\u" ).hex ( c, 4 );

			out.add ( L'\'' );

			return reader.ok;

		}

		case 0x04:
			put_integer ( out, static_cast < int8_t > ( read_u8 ( reader ) ) );
			return reader.ok;

		case 0x05:
			out.number ( read_u8 ( reader ) );
			return reader.ok;

		case 0x06:
			put_integer ( out, static_cast < int16_t > ( read_u16 ( reader ) ) );
			return reader.ok;

		case 0x07:
			out.number ( read_u16 ( reader ) );
			return reader.ok;

		case 0x08:
			put_integer ( out, static_cast < int32_t > ( read_u32 ( reader ) ) );
			return reader.ok;

		case 0x09: {

			uint32_t value = read_u32 ( reader );

			out.number ( value );

			if ( value > 0x7FFFFFFF )
				out.add ( L'u' );

			return reader.ok;

		}

		case 0x0A:
			put_integer ( out, static_cast < int64_t > ( read_u64 ( reader ) ) );
			out.add ( L'L' );
			return reader.ok;

		case 0x0B: {

			uint64_t value = read_u64 ( reader );

			if ( value > 0x7FFFFFFFFFFFFFFFull )
				out.add ( L"0x" ).hex ( value );
			else
				out.number ( static_cast < int64_t > ( value ) );

			out.add ( L"UL" );

			return reader.ok;

		}

		case 0x0C:
		case 0x0D: {

			wchar_t digits [ 64 ];
			double value = element == 0x0C ? static_cast < double > ( __builtin_bit_cast ( float, read_u32 ( reader ) ) ) : __builtin_bit_cast ( double, read_u64 ( reader ) );

			base::real_text ( value, element == 0x0C, digits, 64 );
			out.add ( digits );

			if ( element == 0x0C )
				out.add ( L'f' );

			return reader.ok;

		}

		case 0x0E:
		case 0x50: {

			const uint8_t* text = nullptr;
			uint32_t length = 0;
			bool empty = false;

			if ( !read_text ( reader, text, length, empty ) )
				return false;

			if ( empty ) {

				out.add ( L"null" );

				return true;

			}

			if ( element == 0x0E ) {

				put_quoted ( out, text, length );

				return true;

			}

			out.add ( L"typeof(" );
			put_type_name ( out, text, length );
			out.add ( L')' );

			return true;

		}

		default:
			return false;

	}

}

bool decompiler::managed::print_enum_value ( const loader::clr::model* owner, int32_t type, const known_enum* known, base::writer& out, attribute_reader& reader ) {

	uint8_t width = owner && type >= 0 ? enum_width ( *owner, type ) : 0x08;
	int64_t value = 0;

	switch ( width ) {

		case 0x02:
		case 0x04:
		case 0x05:
			value = width == 0x04 ? static_cast < int8_t > ( read_u8 ( reader ) ) : static_cast < int64_t > ( read_u8 ( reader ) );
			break;

		case 0x03:
		case 0x06:
		case 0x07:
			value = width == 0x06 ? static_cast < int16_t > ( read_u16 ( reader ) ) : static_cast < int64_t > ( read_u16 ( reader ) );
			break;

		case 0x0A:
		case 0x0B:
			value = static_cast < int64_t > ( read_u64 ( reader ) );
			break;

		case 0x09:
			value = static_cast < int64_t > ( read_u32 ( reader ) );
			break;

		default:
			value = static_cast < int32_t > ( read_u32 ( reader ) );
			break;

	}

	if ( !reader.ok )
		return false;

	if ( owner && type >= 0 )
		enum_value_text ( *owner, type, value, out );
	else if ( !known || !known_enum_text ( *known, value, out ) )
		put_integer ( out, value );

	return true;

}

bool decompiler::managed::print_tagged ( const method_state& state, base::writer& out, attribute_reader& reader, const attribute_tag& tag, int32_t depth ) {

	if ( depth > 8 )
		return false;

	if ( tag.tag == 0x51 ) {

		attribute_tag inner;

		return read_tag ( reader, inner ) && print_tagged ( state, out, reader, inner, depth + 1 );

	}

	if ( tag.tag == 0x55 ) {

		const loader::clr::model* owner = nullptr;
		int32_t type = tag.type_name ? type_named ( *state.source, tag.type_name, tag.type_length, owner ) : -1;
		const known_enum* known = owner ? nullptr : find_known_enum_serialized ( tag.type_name, tag.type_length );

		return print_enum_value ( owner, type, known, out, reader );

	}

	if ( tag.tag == 0x1D ) {

		uint32_t count = read_u32 ( reader );

		if ( count == 0xFFFFFFFFu ) {

			out.add ( L"null" );

			return reader.ok;

		}

		attribute_tag element;

		element.tag = tag.element;
		element.type_name = tag.type_name;
		element.type_length = tag.type_length;
		out.add ( L"new " );

		const wchar_t* names [ 16 ] = { L"object", L"object", L"bool", L"char", L"sbyte", L"byte", L"short", L"ushort", L"int", L"uint", L"long", L"ulong", L"float", L"double", L"string", L"object" };

		if ( tag.element == 0x55 && tag.type_name )
			put_type_name ( out, tag.type_name, tag.type_length );
		else if ( tag.element == 0x50 )
			out.add ( L"Type" );
		else
			out.add ( tag.element < 16 ? names [ tag.element ] : L"object" );

		out.add ( L"[] { " );

		for ( uint32_t i = 0; i < count && reader.ok && out.size ( ) < base::writer::capacity - 200; i++ ) {

			if ( i )
				out.add ( L", " );

			if ( !print_tagged ( state, out, reader, element, depth + 1 ) )
				return false;

		}

		out.add ( L" }" );

		return reader.ok;

	}

	return print_scalar ( out, reader, tag.tag );

}

bool decompiler::managed::print_element ( const method_state& state, base::writer& out, attribute_reader& reader, const uint8_t*& sig, const uint8_t* sig_end, int32_t depth ) {

	if ( sig >= sig_end || depth > 8 )
		return false;

	uint8_t kind = *sig;

	if ( kind >= 0x02 && kind <= 0x0E ) {

		sig++;

		return print_scalar ( out, reader, kind );

	}

	if ( kind == 0x1C ) {

		sig++;

		attribute_tag tag;

		return read_tag ( reader, tag ) && print_tagged ( state, out, reader, tag, depth + 1 );

	}

	if ( kind == 0x11 || kind == 0x12 ) {

		bool ok = true;

		sig++;

		uint32_t token = coded_type ( loader::clr::compressed ( sig, sig_end, ok ) );

		if ( !ok )
			return false;

		if ( type_is ( *state.source, token, "System", "Type" ) )
			return print_scalar ( out, reader, 0x50 );

		loader::clr::type_handle handle = loader::clr::resolve_type ( *state.source, token, 0 );
		const known_enum* known = handle.owner ? nullptr : find_known_enum ( type_space ( *state.source, token ), type_simple ( *state.source, token ) );

		return print_enum_value ( handle.owner, handle.type, known, out, reader );

	}

	if ( kind == 0x1D ) {

		sig++;

		const uint8_t* element = sig;

		if ( !skip_type ( sig, sig_end, 0 ) )
			return false;

		uint32_t count = read_u32 ( reader );

		if ( count == 0xFFFFFFFFu ) {

			out.add ( L"null" );

			return reader.ok;

		}

		base::writer type;
		const uint8_t* probe = element;

		sig_text ( state, probe, sig_end, -1, type, 0 );
		out.add ( L"new " ).add ( type.text ( ) ).add ( L"[] { " );

		for ( uint32_t i = 0; i < count && reader.ok && out.size ( ) < base::writer::capacity - 200; i++ ) {

			const uint8_t* each = element;

			if ( i )
				out.add ( L", " );

			if ( !print_element ( state, out, reader, each, sig_end, depth + 1 ) )
				return false;

		}

		out.add ( L" }" );

		return reader.ok;

	}

	return false;

}

void decompiler::managed::attribute_name ( const loader::clr::model& source, uint32_t type, base::writer& out ) {

	base::writer full;

	if ( ( type >> 24 ) == 0x1B ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;
		bool ok = true;

		if ( source.blob ( source.cell ( loader::clr::table::TYPE_SPEC, type & 0xFFFFFF, 0 ), at, length ) && length > 2 && at [ 0 ] == 0x15 ) {

			const uint8_t* end = at + length;

			at += 2;
			type = coded_type ( loader::clr::compressed ( at, end, ok ) );

		}

	}

	plain_name ( source, type, full );

	const wchar_t* text = full.text ( );
	int32_t length = full.size ( );
	const wchar_t* suffix = L"Attribute";

	if ( length > 9 ) {

		bool matches = true;

		for ( int32_t i = 0; i < 9; i++ )
			matches = matches && text [ length - 9 + i ] == suffix [ i ];

		if ( matches )
			length -= 9;

	}

	for ( int32_t i = 0; i < length; i++ )
		out.add ( text [ i ] );

}

bool decompiler::managed::attribute_text ( const method_state& state, uint32_t row, base::writer& name, base::writer& args ) {

	const loader::clr::model& source = *state.source;
	uint32_t constructor = source.decode_coded ( loader::clr::coded::CUSTOM_ATTRIBUTE_TYPE, source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, row, 1 ) );
	uint32_t type = attribute_type ( source, constructor );

	if ( !type || hidden_attribute_type ( source, type ) )
		return false;

	attribute_name ( source, type, name );

	uint32_t signature = ( constructor >> 24 ) == 0x06 ? source.methods [ static_cast < size_t > ( source.method_row ( constructor & 0xFFFFFF ) ) ].signature : source.cell ( loader::clr::table::MEMBER_REF, constructor & 0xFFFFFF, 2 );
	const uint8_t* sig = nullptr;
	uint32_t sig_length = 0;
	attribute_reader reader;
	uint32_t length = 0;

	if ( !source.blob ( signature, sig, sig_length ) || !sig_length )
		return true;

	if ( !source.blob ( source.cell ( loader::clr::table::CUSTOM_ATTRIBUTE, row, 2 ), reader.at, length ) || length < 2 )
		return true;

	reader.end = reader.at + length;

	const uint8_t* sig_end = sig + sig_length;
	bool ok = true;
	uint8_t convention = *sig++;

	if ( convention & 0x10 )
		loader::clr::compressed ( sig, sig_end, ok );

	uint32_t count = loader::clr::compressed ( sig, sig_end, ok );

	if ( !ok || !skip_type ( sig, sig_end, 0 ) || read_u16 ( reader ) != 1 )
		return true;

	int32_t listed = 0;

	for ( uint32_t i = 0; i < count && reader.ok; i++ ) {

		base::writer value;

		if ( !print_element ( state, value, reader, sig, sig_end, 0 ) ) {

			args.clear ( );
			args.add ( L"/* undecoded arguments */" );

			return true;

		}

		args.add ( listed++ ? L", " : L"" ).add ( value.text ( ) );

	}

	uint32_t named = reader.at + 2 <= reader.end ? read_u16 ( reader ) : 0;

	for ( uint32_t i = 0; i < named && reader.ok; i++ ) {

		uint32_t kind = read_u8 ( reader );
		attribute_tag tag;
		const uint8_t* text = nullptr;
		uint32_t text_length = 0;
		bool empty = false;
		base::writer value;

		if ( ( kind != 0x53 && kind != 0x54 ) || !read_tag ( reader, tag ) || !read_text ( reader, text, text_length, empty ) || empty || !print_tagged ( state, value, reader, tag, 0 ) )
			break;

		char member [ 256 ] = { };

		for ( uint32_t k = 0; k < text_length && k < 255; k++ )
			member [ k ] = static_cast < char > ( text [ k ] );

		args.add ( listed++ ? L", " : L"" );
		loader::clr::put_utf8 ( args, member );
		args.add ( L" = " ).add ( value.text ( ) );

	}

	return true;

}

void decompiler::managed::print_pseudo ( const method_state& state, text_sink& sink, uint32_t parent, uint64_t address ) {

	const loader::clr::model& source = *state.source;
	uint32_t kind = parent >> 24;
	uint32_t row = parent & 0xFFFFFF;

	if ( kind == 0x02 && row && row <= static_cast < uint32_t > ( source.types.count ( ) ) && ( source.types [ row - 1 ].flags & 0x2000 ) )
		sink_line ( sink, L"[Serializable]", syntax::TYPE, address );

	if ( kind == 0x04 && row && row <= static_cast < uint32_t > ( source.fields.count ( ) ) && ( source.fields [ row - 1 ].flags & 0x80 ) )
		sink_line ( sink, L"[NonSerialized]", syntax::TYPE, address );

	if ( kind != 0x06 )
		return;

	for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::IMPL_MAP ); r++ ) {

		if ( source.decode_coded ( loader::clr::coded::MEMBER_FORWARDED, source.cell ( loader::clr::table::IMPL_MAP, r, 1 ) ) != parent )
			continue;

		base::writer text;
		uint32_t scope = source.cell ( loader::clr::table::IMPL_MAP, r, 3 );
		const char* entry = source.string ( source.cell ( loader::clr::table::IMPL_MAP, r, 2 ) );
		int32_t method = source.method_row ( row );
		const char* own = method >= 0 ? source.string ( source.methods [ static_cast < size_t > ( method ) ].name ) : "";

		text.add ( L"[DllImport(\"" );
		loader::clr::put_utf8 ( text, source.string ( source.cell ( loader::clr::table::MODULE_REF, scope, 0 ) ) );
		text.add ( L"\"" );

		if ( entry [ 0 ] && !same_text_utf8 ( entry, own ) ) {

			text.add ( L", EntryPoint = \"" );
			loader::clr::put_utf8 ( text, entry );
			text.add ( L"\"" );

		}

		uint32_t flags = source.cell ( loader::clr::table::IMPL_MAP, r, 0 );

		if ( ( flags & 0x0006 ) == 0x0002 )
			text.add ( L", CharSet = CharSet.Ansi" );
		else if ( ( flags & 0x0006 ) == 0x0004 )
			text.add ( L", CharSet = CharSet.Unicode" );
		else if ( ( flags & 0x0006 ) == 0x0006 )
			text.add ( L", CharSet = CharSet.Auto" );

		if ( flags & 0x0040 )
			text.add ( L", SetLastError = true" );

		if ( flags & 0x0001 )
			text.add ( L", ExactSpelling = true" );

		text.add ( L")]" );
		sink_line ( sink, text.text ( ), syntax::TYPE, address );

		break;

	}

}

void decompiler::managed::print_attributes ( const method_state& state, text_sink& sink, uint32_t parent, uint64_t address ) {

	base::list < uint32_t > rows;

	print_pseudo ( state, sink, parent, address );
	collect_attributes ( *state.source, parent, rows );

	for ( uint32_t r : rows ) {

		base::writer name;
		base::writer args;

		if ( !attribute_text ( state, r, name, args ) )
			continue;

		sink_begin ( sink, address );
		sink_put ( sink, L"[" );
		sink_put ( sink, name.text ( ), syntax::TYPE );

		if ( args.size ( ) ) {

			sink_put ( sink, L"(" );
			sink_put ( sink, args.text ( ) );
			sink_put ( sink, L")" );

		}

		sink_put ( sink, L"]" );
		sink_end ( sink );

	}

}

void decompiler::managed::inline_attributes ( const method_state& state, text_sink& sink, uint32_t parent ) {

	base::list < uint32_t > rows;

	collect_attributes ( *state.source, parent, rows );

	for ( uint32_t r : rows ) {

		base::writer name;
		base::writer args;

		if ( !attribute_text ( state, r, name, args ) )
			continue;

		sink_put ( sink, L"[" );
		sink_put ( sink, name.text ( ), syntax::TYPE );

		if ( args.size ( ) ) {

			sink_put ( sink, L"(" );
			sink_put ( sink, args.text ( ) );
			sink_put ( sink, L")" );

		}

		sink_put ( sink, L"] " );

	}

}

void decompiler::managed::print_constraints ( const method_state& state, text_sink& sink, uint32_t owner ) {

	const loader::clr::model& source = *state.source;
	int32_t count = generic_count ( source, owner );

	for ( int32_t n = 0; n < count; n++ ) {

		uint32_t row = 0;

		for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::GENERIC_PARAM ) && !row; r++ ) {

			if ( source.decode_coded ( loader::clr::coded::TYPE_OR_METHOD_DEF, source.cell ( loader::clr::table::GENERIC_PARAM, r, 2 ) ) == owner && source.cell ( loader::clr::table::GENERIC_PARAM, r, 0 ) == static_cast < uint32_t > ( n ) )
				row = r;

		}

		if ( !row )
			continue;

		uint32_t flags = source.cell ( loader::clr::table::GENERIC_PARAM, row, 1 );
		base::list < uint32_t > types;
		bool value_type = ( flags & 0x08 ) != 0;

		for ( uint32_t r = 1; r <= source.rows ( loader::clr::table::GENERIC_PARAM_CONSTRAINT ); r++ ) {

			if ( source.cell ( loader::clr::table::GENERIC_PARAM_CONSTRAINT, r, 0 ) != row )
				continue;

			uint32_t token = source.decode_coded ( loader::clr::coded::TYPE_DEF_OR_REF, source.cell ( loader::clr::table::GENERIC_PARAM_CONSTRAINT, r, 1 ) );

			if ( token && !( value_type && type_is ( source, token, "System", "ValueType" ) ) )
				types.push ( token );

		}

		if ( !( flags & 0x1C ) && types.empty ( ) )
			continue;

		int32_t parts = 0;

		sink_put ( sink, L" " );
		sink_put ( sink, L"where", syntax::KEYWORD );
		sink_put ( sink, L" " );

		base::writer name;

		loader::clr::put_utf8 ( name, source.string ( source.cell ( loader::clr::table::GENERIC_PARAM, row, 3 ) ) );
		sink_put ( sink, name.text ( ), syntax::TYPE );
		sink_put ( sink, L" : " );

		if ( flags & 0x04 ) {

			sink_put ( sink, L"class", syntax::KEYWORD );
			parts++;

		} else if ( value_type ) {

			sink_put ( sink, L"struct", syntax::KEYWORD );
			parts++;

		}

		for ( uint32_t token : types ) {

			if ( parts++ )
				sink_put ( sink, L", " );

			print_token_type ( state, sink, token );

		}

		if ( ( flags & 0x10 ) && !value_type ) {

			if ( parts++ )
				sink_put ( sink, L", " );

			sink_put ( sink, L"new()", syntax::KEYWORD );

		}

	}

}

uint32_t decompiler::managed::param_row ( const loader::clr::model& source, int32_t method, int32_t sequence ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return 0;

	uint32_t row = static_cast < uint32_t > ( method + 1 );
	uint32_t first = source.cell ( loader::clr::table::METHOD_DEF, row, 5 );
	uint32_t last = row < source.rows ( loader::clr::table::METHOD_DEF ) ? source.cell ( loader::clr::table::METHOD_DEF, row + 1, 5 ) : source.rows ( loader::clr::table::PARAM ) + 1;

	for ( uint32_t r = first; r && r < last && r <= source.rows ( loader::clr::table::PARAM ); r++ ) {

		if ( static_cast < int32_t > ( source.cell ( loader::clr::table::PARAM, r, 1 ) ) == sequence )
			return r;

	}

	return 0;

}