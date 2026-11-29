#include "loader/idb/types/types.h"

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

		case 0xD0:
		case 0xE0:
			return L"__userpurge";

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

	if ( ( convention & 0xF0 ) == 0xA0 ) {

		uint32_t spoiled = convention & 0x0F;

		if ( spoiled == 15 )
			attributes = in.byte ( );
		else {

			for ( uint32_t i = 0; i < spoiled && !in.failed; i++ ) {

				if ( in.byte ( ) & 0x80 )
					in.byte ( );

			}

		}

		convention = in.byte ( );

	}

	if ( in.failed || ( convention & 0xF0 ) >= 0xD0 || ( convention & 0xF0 ) == 0xA0 )
		return false;

	type_cursor result = in;
	base::writer skipped;

	if ( !render_type ( data, in, L"", nullptr, skipped, depth + 1 ) )
		return false;

	bool no_arguments = ( convention & 0xF0 ) == 0x20;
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

		if ( !render_type ( data, in, label.text ( ), nullptr, argument, depth + 1 ) )
			return false;

		if ( i )
			arguments.add ( L", " );

		arguments.add ( argument.text ( ) );

	}

	if ( ( convention & 0xF0 ) == 0x40 )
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

	inner.add ( L"(" ).add ( arguments.text ( ) ).add ( L")" );

	return render_type ( data, result, inner.text ( ), nullptr, out, depth + 1 );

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
			name = L"long double";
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
