#include "loader/idb/types/types.h"
#include "base/strings/strings.h"

const wchar_t* const loader::idb::byte_registers [ 8 ] = { L"al", L"cl", L"dl", L"bl", L"spl", L"bpl", L"sil", L"dil" };

const wchar_t* const loader::idb::word_registers [ 8 ] = { L"ax", L"cx", L"dx", L"bx", L"sp", L"bp", L"si", L"di" };

const wchar_t* const loader::idb::half_registers [ 8 ] = { L"al", L"cl", L"dl", L"bl", L"ah", L"ch", L"dh", L"bh" };

const wchar_t* const loader::idb::segment_registers [ 6 ] = { L"es", L"cs", L"ss", L"ds", L"fs", L"gs" };

const loader::idb::typedef_width loader::idb::standard_widths [ 61 ] = {
	{ L"size_t", 0 }, { L"ssize_t", 0 }, { L"SIZE_T", 0 }, { L"SSIZE_T", 0 }, { L"uintptr_t", 0 }, { L"intptr_t", 0 }, { L"ptrdiff_t", 0 }, { L"rsize_t", 0 },
	{ L"ULONG_PTR", 0 }, { L"LONG_PTR", 0 }, { L"UINT_PTR", 0 }, { L"INT_PTR", 0 }, { L"DWORD_PTR", 0 }, { L"WPARAM", 0 }, { L"LPARAM", 0 }, { L"LRESULT", 0 },
	{ L"SOCKET", 0 }, { L"BSTR", 0 }, { L"FARPROC", 0 }, { L"DWORD", 4 }, { L"UINT", 4 }, { L"ULONG", 4 }, { L"LONG", 4 }, { L"INT", 4 },
	{ L"BOOL", 4 }, { L"HRESULT", 4 }, { L"NTSTATUS", 4 }, { L"LSTATUS", 4 }, { L"errno_t", 4 }, { L"LCID", 4 }, { L"LCTYPE", 4 }, { L"COLORREF", 4 },
	{ L"ACCESS_MASK", 4 }, { L"REGSAM", 4 }, { L"UINT32", 4 }, { L"INT32", 4 }, { L"DWORD32", 4 }, { L"ULONG32", 4 }, { L"LONG32", 4 }, { L"WORD", 2 },
	{ L"USHORT", 2 }, { L"SHORT", 2 }, { L"WCHAR", 2 }, { L"ATOM", 2 }, { L"LANGID", 2 }, { L"UINT16", 2 }, { L"INT16", 2 }, { L"BYTE", 1 },
	{ L"CHAR", 1 }, { L"UCHAR", 1 }, { L"BOOLEAN", 1 }, { L"UINT8", 1 }, { L"INT8", 1 }, { L"QWORD", 8 }, { L"ULONGLONG", 8 }, { L"LONGLONG", 8 },
	{ L"DWORD64", 8 }, { L"ULONG64", 8 }, { L"LONG64", 8 }, { L"UINT64", 8 }, { L"INT64", 8 }
};

uint8_t loader::idb::type_cursor::peek ( ) const {

	return !failed && at < end ? *at : 0;

}

uint8_t loader::idb::type_cursor::byte ( ) {

	if ( failed || at >= end ) {

		failed = true;

		return 0;

	}

	return *at++;

}

uint32_t loader::idb::type_cursor::dt ( ) {

	uint32_t first = byte ( );

	if ( !first ) {

		failed = true;

		return 0;

	}

	uint32_t value = first;

	if ( first & 0x80 ) {

		uint32_t second = byte ( );

		value = ( first & 0x7F ) | ( second << 7 );

	}

	return value - 1;

}

uint32_t loader::idb::type_cursor::de ( ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 6; i++ ) {

		uint32_t part = byte ( );

		if ( failed )
			return 0;

		if ( part & 0x80 ) {

			value = ( value << 7 ) | ( part & 0x7F );

			continue;

		}

		return ( value << 6 ) | ( part & 0x3F );

	}

	failed = true;

	return 0;

}

bool loader::idb::type_cursor::name ( base::writer& out ) {

	uint32_t length = dt ( );

	if ( failed || length > static_cast < uint32_t > ( end - at ) ) {

		failed = true;

		return false;

	}

	for ( uint32_t i = 0; i < length; i++ )
		out.add ( static_cast < wchar_t > ( at [ i ] ) );

	at += length;

	return true;

}

bool loader::idb::type_cursor::done ( ) const {

	return failed || at >= end || !*at;

}

const wchar_t* loader::idb::simple_type ( uint8_t value, bool wide ) {

	uint8_t kind = value & 0x0F;
	uint8_t modifier = value & 0x30;

	switch ( kind ) {

		case 0x00:
			return modifier == 0x00 ? L"_UNKNOWN" : ( modifier == 0x10 ? L"_WORD" : ( modifier == 0x20 ? L"_QWORD" : L"_OWORD" ) );

		case 0x01:
			return modifier == 0x00 ? L"void" : ( modifier == 0x10 ? L"_BYTE" : ( modifier == 0x20 ? L"_DWORD" : L"_UNKNOWN" ) );

		case 0x02:
			return modifier == 0x00 ? L"__int8" : ( modifier == 0x10 ? L"signed __int8" : ( modifier == 0x20 ? L"unsigned __int8" : L"char" ) );

		case 0x03:
			return modifier == 0x00 ? L"__int16" : ( modifier == 0x10 ? L"signed __int16" : ( modifier == 0x20 ? L"unsigned __int16" : L"wchar_t" ) );

		case 0x04:
			return modifier == 0x00 ? L"__int32" : ( modifier == 0x10 ? L"signed __int32" : ( modifier == 0x20 ? L"unsigned __int32" : L"__int32" ) );

		case 0x05:
			return modifier == 0x00 ? L"__int64" : ( modifier == 0x10 ? L"signed __int64" : ( modifier == 0x20 ? L"unsigned __int64" : L"__int64" ) );

		case 0x06:
			return modifier == 0x00 ? L"__int128" : ( modifier == 0x10 ? L"signed __int128" : ( modifier == 0x20 ? L"unsigned __int128" : L"__int128" ) );

		case 0x07:
			return modifier == 0x00 ? L"int" : ( modifier == 0x10 ? L"signed int" : ( modifier == 0x20 ? L"unsigned int" : L"int" ) );

		case 0x08:
			return modifier == 0x00 ? L"bool" : ( modifier == 0x10 ? L"_BOOL1" : ( modifier == 0x20 ? ( wide ? L"_BOOL8" : L"_BOOL2" ) : L"_BOOL4" ) );

		case 0x09:
			return modifier == 0x00 ? L"float" : ( modifier == 0x10 ? L"double" : ( modifier == 0x20 ? L"long double" : L"_TBYTE" ) );

		default:
			return nullptr;

	}

}

const wchar_t* loader::idb::calling_name ( uint8_t convention ) {

	switch ( convention & 0xF0 ) {

		case 0x20:
		case 0x30:
		case 0x40:
			return L"__cdecl";

		case 0x50:
			return L"__stdcall";

		case 0x60:
			return L"__pascal";

		case 0x70:
			return L"__fastcall";

		case 0x80:
			return L"__thiscall";

		case 0xB0:
			return L"__golang";

		case 0xE0:
			return L"__userpurge";

		case 0xD0:
		case 0xF0:
			return L"__usercall";

		default:
			return L"";

	}

}

bool loader::idb::local_type_name ( const database& data, uint32_t ordinal, base::writer& out ) {

	int32_t low = 0;
	int32_t high = data.local_types.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const local_type& item = data.local_types [ static_cast < size_t > ( middle ) ];

		if ( item.ordinal == ordinal ) {

			if ( item.name.empty ( ) )
				break;

			out.add ( item.name.get ( ) );

			return true;

		}

		if ( item.ordinal < ordinal )
			low = middle + 1;
		else
			high = middle - 1;

	}

	out.add ( L"#" ).number ( ordinal );

	return false;

}

bool loader::idb::named_type ( const database& data, type_cursor& in, base::writer& out ) {

	uint32_t length = in.dt ( );

	if ( in.failed || length > static_cast < uint32_t > ( in.end - in.at ) )
		return false;

	if ( length >= 2 && in.at [ 0 ] == '#' ) {

		type_cursor number;

		number.at = in.at + 1;
		number.end = in.at + length;

		uint32_t ordinal = number.de ( );

		in.at += length;

		if ( number.failed )
			return false;

		local_type_name ( data, ordinal, out );

		return true;

	}

	for ( uint32_t i = 0; i < length; i++ )
		out.add ( static_cast < wchar_t > ( in.at [ i ] ) );

	in.at += length;

	return length > 0;

}

void loader::idb::join_declarator ( base::writer& out, const wchar_t* type, const wchar_t* declarator ) {

	out.add ( type );

	if ( declarator && declarator [ 0 ] ) {

		if ( declarator [ 0 ] != L'[' )
			out.add ( L" " );

		out.add ( declarator );

	}

}

void loader::idb::skip_attributes ( type_cursor& in ) {

	if ( in.peek ( ) != 0xFE )
		return;

	in.byte ( );

	uint32_t value = in.dt ( );

	if ( !( value & 0x10 ) )
		return;

	uint32_t count = in.dt ( );

	for ( uint32_t i = 0; i < count && !in.failed; i++ ) {

		base::writer skip;

		in.name ( skip );
		skip.clear ( );
		in.name ( skip );

	}

}

bool loader::idb::render_type ( const database& data, type_cursor& in, const wchar_t* declarator, type_cursor* fields, base::writer& out, int32_t depth ) {

	if ( depth > 24 )
		return false;

	uint8_t head = in.byte ( );

	if ( in.failed )
		return false;

	uint8_t kind = head & 0x0F;
	uint8_t modifier = head & 0x30;
	bool constant = ( head & 0x40 ) != 0;
	bool volatile_type = ( head & 0x80 ) != 0;

	if ( kind <= 0x09 ) {

		base::writer type;

		if ( constant )
			type.add ( L"const " );

		if ( volatile_type )
			type.add ( L"volatile " );

		type.add ( simple_type ( head, data.wide ) );
		join_declarator ( out, type.text ( ), declarator );

		return true;

	}

	if ( kind == 0x0A ) {

		if ( modifier == 0x30 )
			return false;

		skip_attributes ( in );

		base::writer inner;
		uint8_t pointee = in.peek ( ) & 0x0F;
		bool wrap = pointee == 0x0B || pointee == 0x0C;

		if ( wrap )
			inner.add ( L"(" );

		inner.add ( L"*" );

		if ( constant )
			inner.add ( L"const" ).add ( declarator && declarator [ 0 ] ? L" " : L"" );

		inner.add ( declarator );

		if ( wrap )
			inner.add ( L")" );

		return render_type ( data, in, inner.text ( ), nullptr, out, depth + 1 );

	}

	if ( kind == 0x0B ) {

		if ( !( modifier & 0x10 ) )
			return false;

		uint32_t count = in.dt ( );

		if ( in.failed )
			return false;

		base::writer inner;

		inner.add ( declarator ).add ( L"[" );

		if ( count )
			inner.number ( count );

		inner.add ( L"]" );

		return render_type ( data, in, inner.text ( ), nullptr, out, depth + 1 );

	}

	if ( kind == 0x0C )
		return render_function ( data, in, declarator, fields, out, depth );

	if ( kind == 0x0D ) {

		base::writer type;

		if ( constant )
			type.add ( L"const " );

		if ( modifier == 0x30 ) {

			if ( !named_type ( data, in, type ) )
				return false;

		} else {

			uint32_t count = in.dt ( );

			if ( in.failed || count )
				return false;

			type.add ( modifier == 0x00 ? L"struct " : ( modifier == 0x10 ? L"union " : L"enum " ) );

			if ( !named_type ( data, in, type ) )
				return false;

		}

		join_declarator ( out, type.text ( ), declarator );

		return true;

	}

	return false;

}

bool loader::idb::render_function ( const database& data, type_cursor& in, const wchar_t* declarator, type_cursor* fields, base::writer& out, int32_t depth ) {

	uint8_t convention = in.byte ( );
	uint8_t attributes = 0;
	uint32_t extended = 0;

	if ( ( convention & 0xF0 ) == 0xA0 ) {

		uint32_t spoiled = convention & 0x0F;

		if ( spoiled == 15 ) {

			attributes = in.byte ( );

			if ( attributes & 0x80 ) {

				extended = in.de ( );
				attributes &= 0x7F;

				if ( extended & 0x02 )
					attributes |= 0x01;

			}

		} else {

			for ( uint32_t i = 0; i < spoiled && !in.failed; i++ ) {

				if ( in.byte ( ) & 0x80 )
					in.byte ( );

			}

		}

		convention = in.byte ( );

	}

	uint8_t family = convention & 0xF0;
	bool special = family >= 0xD0;
	bool explicit_stack = ( extended & 0x200 ) != 0;

	if ( in.failed || family == 0xA0 )
		return false;

	type_cursor result = in;
	base::writer skipped;
	uint8_t result_head = in.peek ( );

	if ( !render_type ( data, in, L"", nullptr, skipped, depth + 1 ) )
		return false;

	base::writer result_place;

	if ( special && result_head != 0x01 ) {

		type_cursor sized = result;

		if ( !location_text ( data, in, type_size ( data, sized, 0 ), true, result_place ) )
			return false;

	}

	bool no_arguments = family == 0x20;
	uint32_t count = no_arguments ? 0 : in.dt ( );

	if ( in.failed || count > 256 )
		return false;

	base::writer arguments;

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( in.peek ( ) == 0xFF ) {

			in.byte ( );
			in.dt ( );

		}

		base::writer label;

		if ( fields && !fields->done ( ) )
			fields->name ( label );

		base::writer argument;
		type_cursor sized = in;

		if ( !render_type ( data, in, label.text ( ), nullptr, argument, depth + 1 ) )
			return false;

		if ( special ) {

			base::writer place;

			if ( !location_text ( data, in, type_size ( data, sized, 0 ), explicit_stack, place ) )
				return false;

			argument.add ( place.text ( ) );

		}

		if ( i )
			arguments.add ( L", " );

		arguments.add ( argument.text ( ) );

	}

	if ( family == 0x40 || family == 0xD0 )
		arguments.add ( count ? L", ..." : L"..." );

	if ( no_arguments )
		arguments.add ( L"void" );

	base::writer inner;
	base::writer call;

	call.add ( calling_name ( convention ) );

	if ( attributes & 0x01 )
		call.add ( call.size ( ) ? L" __noreturn" : L"__noreturn" );

	if ( declarator && declarator [ 0 ] == L'(' ) {

		inner.add ( L"(" );

		if ( call.size ( ) )
			inner.add ( call.text ( ) ).add ( L" " );

		inner.add ( declarator + 1 );

	} else {

		if ( call.size ( ) )
			inner.add ( call.text ( ) ).add ( declarator && declarator [ 0 ] ? L" " : L"" );

		inner.add ( declarator );

	}

	inner.add ( result_place.text ( ) );
	inner.add ( L"(" ).add ( arguments.text ( ) ).add ( L")" );

	return render_type ( data, result, inner.text ( ), nullptr, out, depth + 1 );

}

bool loader::idb::register_text ( uint32_t reg, uint64_t size, bool wide, base::writer& out ) {

	if ( reg < 8 ) {

		if ( size == 1 )
			out.add ( byte_registers [ reg ] );
		else if ( size == 2 )
			out.add ( word_registers [ reg ] );
		else if ( size == 4 || ( size != 8 && !wide ) )
			out.add ( L"e" ).add ( word_registers [ reg ] );
		else
			out.add ( L"r" ).add ( word_registers [ reg ] );

		return true;

	}

	if ( reg < 16 ) {

		out.add ( L"r" ).number ( reg );

		if ( size == 1 )
			out.add ( L"b" );
		else if ( size == 2 )
			out.add ( L"w" );
		else if ( size == 4 )
			out.add ( L"d" );

		return true;

	}

	if ( reg < 28 ) {

		out.add ( reg < 24 ? half_registers [ reg - 16 ] : byte_registers [ reg - 20 ] );

		return true;

	}

	if ( reg >= 29 && reg <= 34 ) {

		out.add ( segment_registers [ reg - 29 ] );

		return true;

	}

	if ( reg >= 45 && reg <= 52 ) {

		out.add ( L"st" ).number ( reg - 45 );

		return true;

	}

	if ( reg >= 56 && reg <= 63 ) {

		out.add ( L"mm" ).number ( reg - 56 );

		return true;

	}

	if ( reg >= 64 && reg <= 79 ) {

		out.add ( L"xmm" ).number ( reg - 64 );

		return true;

	}

	return false;

}

bool loader::idb::location_text ( const database& data, type_cursor& in, uint64_t size, bool explicit_stack, base::writer& out ) {

	uint8_t first = in.byte ( );
	uint64_t shown = size ? size : ( data.wide ? 8 : 4 );

	if ( in.failed || !first )
		return false;

	if ( first == 0x80 ) {

		if ( explicit_stack )
			out.add ( L"@<^0." ).number ( static_cast < int64_t > ( shown ) ).add ( L">" );

		return true;

	}

	if ( first == 0xFF ) {

		uint8_t kind = in.byte ( );

		if ( in.failed || ( kind & 0x0F ) != 1 )
			return false;

		uint32_t offset = in.de ( );

		in.de ( );

		if ( in.failed )
			return false;

		out.add ( L"@<^" ).number ( static_cast < int64_t > ( offset ) ).add ( L"." ).number ( static_cast < int64_t > ( shown ) ).add ( L">" );

		return true;

	}

	base::writer place;

	if ( first & 0x80 ) {

		uint8_t second = in.byte ( );

		if ( in.failed || !second )
			return false;

		uint64_t half = size / 2;

		if ( !register_text ( static_cast < uint32_t > ( second - 1 ), half, data.wide, place ) )
			return false;

		place.add ( L":" );

		if ( !register_text ( static_cast < uint32_t > ( ( first & 0x7F ) - 1 ), half, data.wide, place ) )
			return false;

	} else if ( !register_text ( static_cast < uint32_t > ( first - 1 ), size, data.wide, place ) )
		return false;

	out.add ( L"@<" ).add ( place.text ( ) ).add ( L">" );

	return true;

}

const loader::idb::local_type* loader::idb::local_type_at ( const database& data, uint32_t ordinal ) {

	int32_t low = 0;
	int32_t high = data.local_types.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const local_type& item = data.local_types [ static_cast < size_t > ( middle ) ];

		if ( item.ordinal == ordinal )
			return &item;

		if ( item.ordinal < ordinal )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

uint64_t loader::idb::named_size ( const database& data, const wchar_t* name, int32_t depth ) {

	for ( const local_type& item : data.local_types ) {

		if ( !item.type.empty ( ) && base::same_text ( item.name.get ( ), name ) ) {

			type_cursor in;

			in.at = item.type.data ( );
			in.end = in.at + item.type.size ( );

			return type_size ( data, in, depth + 1 );

		}

	}

	for ( const struct_entry& item : data.structs ) {

		if ( base::same_text ( item.name.get ( ), name ) )
			return item.size;

	}

	for ( const typedef_width& item : standard_widths ) {

		if ( base::same_text ( item.name, name ) )
			return item.size ? item.size : ( data.wide ? 8 : 4 );

	}

	bool upper = name [ 0 ] && name [ 1 ] >= L'A' && name [ 1 ] <= L'Z';

	if ( ( name [ 0 ] == L'P' || name [ 0 ] == L'H' ) && upper )
		return data.wide ? 8 : 4;

	if ( name [ 0 ] == L'L' && name [ 1 ] == L'P' )
		return data.wide ? 8 : 4;

	return 0;

}

uint64_t loader::idb::type_size ( const database& data, type_cursor& in, int32_t depth ) {

	if ( depth > 16 )
		return 0;

	uint8_t head = in.byte ( );
	uint8_t kind = head & 0x0F;
	uint8_t modifier = head & 0x30;

	if ( in.failed )
		return 0;

	switch ( kind ) {

		case 0x00:
			return modifier == 0x10 ? 2 : ( modifier == 0x20 ? 8 : ( modifier == 0x30 ? 16 : 0 ) );

		case 0x01:
			return modifier == 0x10 ? 1 : ( modifier == 0x20 ? 4 : 0 );

		case 0x02:
			return 1;

		case 0x03:
			return 2;

		case 0x04:
		case 0x07:
			return 4;

		case 0x05:
			return 8;

		case 0x06:
			return 16;

		case 0x08:
			return modifier == 0x20 ? ( data.wide ? 8 : 2 ) : ( modifier == 0x30 ? 4 : 1 );

		case 0x09:
			return modifier == 0x00 ? 4 : ( modifier == 0x30 ? 10 : 8 );

		case 0x0A:
			return data.wide ? 8 : 4;

		case 0x0B: {

			if ( !( modifier & 0x10 ) )
				return 0;

			uint32_t count = in.dt ( );

			return in.failed ? 0 : count * type_size ( data, in, depth + 1 );

		}

		case 0x0D: {

			base::writer name;

			if ( modifier == 0x30 ) {

				uint32_t length = in.dt ( );

				if ( in.failed || length > static_cast < uint32_t > ( in.end - in.at ) )
					return 0;

				if ( length >= 2 && in.at [ 0 ] == '#' ) {

					type_cursor number;

					number.at = in.at + 1;
					number.end = in.at + length;

					const local_type* found = local_type_at ( data, number.de ( ) );

					in.at += length;

					if ( number.failed || !found || found->type.empty ( ) )
						return 0;

					type_cursor inner;

					inner.at = found->type.data ( );
					inner.end = inner.at + found->type.size ( );

					return type_size ( data, inner, depth + 1 );

				}

				for ( uint32_t i = 0; i < length; i++ )
					name.add ( static_cast < wchar_t > ( in.at [ i ] ) );

				in.at += length;

				return named_size ( data, name.text ( ), depth );

			}

			uint32_t count = in.dt ( );

			if ( in.failed || count || !named_type ( data, in, name ) )
				return 0;

			return modifier == 0x20 ? 4 : named_size ( data, name.text ( ), depth );

		}

		default:
			return 0;

	}

}

void loader::idb::describe_locals ( database& data ) {

	for ( local_type& item : data.local_types ) {

		if ( item.type.empty ( ) || item.name.empty ( ) )
			continue;

		uint8_t head = item.type [ 0 ];
		base::writer text;

		if ( ( head & 0x0F ) == 0x0D && ( head & 0x30 ) != 0x30 ) {

			type_cursor in;

			in.at = item.type.data ( ) + 1;
			in.end = item.type.data ( ) + item.type.size ( );

			uint32_t count = in.dt ( );
			uint32_t members = ( head & 0x30 ) == 0x20 ? count : count >> 3;

			text.add ( ( head & 0x30 ) == 0x00 ? L"struct " : ( ( head & 0x30 ) == 0x10 ? L"union " : L"enum " ) ).add ( item.name.get ( ) ).add ( L" { " ).number ( members ).add ( members == 1 ? L" member }" : L" members }" );

			for ( const struct_entry& known : data.structs ) {

				if ( base::same_text ( known.name.get ( ), item.name.get ( ) ) ) {

					text.add ( L", " ).number ( static_cast < int64_t > ( known.size ) ).add ( L" bytes" );

					break;

				}

			}

			item.declaration.set ( text.text ( ) );

			continue;

		}

		if ( type_text ( data, item.type.data ( ), static_cast < uint32_t > ( item.type.size ( ) ), item.fields.empty ( ) ? nullptr : item.fields.data ( ), static_cast < uint32_t > ( item.fields.size ( ) ), item.name.get ( ), text ) ) {

			base::writer full;

			full.add ( L"typedef " ).add ( text.text ( ) );
			item.declaration.set ( full.text ( ) );

		}

	}

}

bool loader::idb::type_text ( const database& data, const uint8_t* type, uint32_t size, const uint8_t* fields, uint32_t fields_size, const wchar_t* name, base::writer& out ) {

	type_cursor in;
	type_cursor names;

	in.at = type;
	in.end = type + size;
	names.at = fields;
	names.end = fields ? fields + fields_size : fields;

	base::writer made;

	if ( !render_type ( data, in, name ? name : L"", fields ? &names : nullptr, made, 0 ) || in.failed )
		return false;

	out.add ( made.text ( ) );

	return true;

}

bool loader::idb::flag_type ( uint32_t flags, uint64_t size, base::writer& out ) {

	const wchar_t* name = nullptr;
	uint64_t unit = 1;

	switch ( flags & 0xF0000000u ) {

		case 0x00000000u:
			name = L"char";
			unit = 1;
			break;

		case 0x10000000u:
			name = L"__int16";
			unit = 2;
			break;

		case 0x20000000u:
			name = L"int";
			unit = 4;
			break;

		case 0x30000000u:
			name = L"__int64";
			unit = 8;
			break;

		case 0x40000000u:
			name = L"_TBYTE";
			unit = 10;
			break;

		case 0x50000000u:
			name = L"char";
			unit = 1;
			break;

		case 0x70000000u:
			name = L"__int128";
			unit = 16;
			break;

		case 0x80000000u:
			name = L"float";
			unit = 4;
			break;

		case 0x90000000u:
			name = L"double";
			unit = 8;
			break;

		default:
			name = L"char";
			unit = 1;
			break;

	}

	out.add ( name );

	if ( size > unit && size % unit == 0 )
		out.add ( L"[" ).number ( static_cast < int64_t > ( size / unit ) ).add ( L"]" );
	else if ( size != unit ) {

		out.clear ( );
		out.add ( L"char[" ).number ( static_cast < int64_t > ( size ) ).add ( L"]" );

	}

	return true;

}
