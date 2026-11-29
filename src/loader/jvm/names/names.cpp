#include "loader/jvm/names/names.h"
#include "base/reals/reals.h"

const wchar_t* const loader::jvm::handle_kinds [ 10 ] = { L"REF_none", L"REF_getField", L"REF_getStatic", L"REF_putField", L"REF_putStatic", L"REF_invokeVirtual", L"REF_invokeStatic", L"REF_invokeSpecial", L"REF_newInvokeSpecial", L"REF_invokeInterface" };

bool loader::jvm::names_same_bytes ( const uint8_t* a, uint32_t a_length, const uint8_t* b, uint32_t b_length ) {

	if ( a_length != b_length )
		return false;

	for ( uint32_t i = 0; i < a_length; i++ ) {

		if ( a [ i ] != b [ i ] )
			return false;

	}

	return true;

}

void loader::jvm::member_comment ( const loader::jvm::model& source, int32_t owner, const loader::jvm::pool_entry& item, base::writer& out ) {

	const loader::jvm::pool_entry* pair = source.entry ( owner, item.b );
	const uint8_t* type = nullptr;
	const uint8_t* self = nullptr;
	uint32_t type_length = 0;
	uint32_t self_length = 0;

	source.class_name ( owner, item.a, type, type_length );
	source.class_name ( owner, source.classes [ static_cast < size_t > ( owner ) ].this_class, self, self_length );

	if ( type && !names_same_bytes ( type, type_length, self, self_length ) ) {

		loader::jvm::put_modified ( out, type, type_length, false );
		out.add ( L'.' );

	}

	if ( !pair || pair->tag != loader::jvm::POOL_NAME_TYPE )
		return;

	bool special = source.same ( owner, pair->a, "<init>" ) || source.same ( owner, pair->a, "<clinit>" );

	if ( special )
		out.add ( L'"' );

	loader::jvm::put_utf8 ( source, owner, pair->a, out, false );

	if ( special )
		out.add ( L'"' );

	out.add ( L':' );
	loader::jvm::put_utf8 ( source, owner, pair->b, out, false );

}

void loader::jvm::put_modified ( base::writer& out, const uint8_t* at, uint32_t length, bool dotted ) {

	uint32_t i = 0;

	while ( i < length && out.size ( ) < base::writer::capacity - 2 ) {

		uint32_t value = at [ i ];

		if ( value < 0x80 ) {

			i++;

			if ( dotted && value == '/' )
				value = '.';

		} else if ( ( value & 0xE0 ) == 0xC0 && i + 1 < length ) {

			value = ( ( value & 0x1F ) << 6 ) | ( at [ i + 1 ] & 0x3F );
			i += 2;

		} else if ( ( value & 0xF0 ) == 0xE0 && i + 2 < length ) {

			value = ( ( value & 0x0F ) << 12 ) | ( ( at [ i + 1 ] & 0x3F ) << 6 ) | ( at [ i + 2 ] & 0x3F );
			i += 3;

		} else {

			value = L'?';
			i++;

		}

		out.add ( static_cast < wchar_t > ( value ) );

	}

}

void loader::jvm::put_utf8 ( const model& source, int32_t owner, uint32_t index, base::writer& out, bool dotted ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( source.utf8 ( owner, index, at, length ) )
		put_modified ( out, at, length, dotted );
	else
		out.add ( L"#" ).number ( index );

}

bool loader::jvm::descriptor_type ( const uint8_t*& at, const uint8_t* end, base::writer& out ) {

	int32_t dimensions = 0;

	while ( at < end && *at == '[' ) {

		dimensions++;
		at++;

	}

	if ( at >= end )
		return false;

	uint8_t kind = *at++;

	switch ( kind ) {

		case 'B':
			out.add ( L"byte" );
			break;

		case 'C':
			out.add ( L"char" );
			break;

		case 'D':
			out.add ( L"double" );
			break;

		case 'F':
			out.add ( L"float" );
			break;

		case 'I':
			out.add ( L"int" );
			break;

		case 'J':
			out.add ( L"long" );
			break;

		case 'S':
			out.add ( L"short" );
			break;

		case 'Z':
			out.add ( L"boolean" );
			break;

		case 'V':
			out.add ( L"void" );
			break;

		case 'L': {

			const uint8_t* start = at;

			while ( at < end && *at != ';' )
				at++;

			if ( at >= end )
				return false;

			put_modified ( out, start, static_cast < uint32_t > ( at - start ), true );
			at++;

			break;

		}

		default:
			return false;

	}

	for ( int32_t i = 0; i < dimensions; i++ )
		out.add ( L"[]" );

	return true;

}

void loader::jvm::class_title ( const model& source, int32_t owner, base::writer& out ) {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( owner >= 0 && owner < source.classes.count ( ) && source.class_name ( owner, source.classes [ static_cast < size_t > ( owner ) ].this_class, at, length ) )
		put_modified ( out, at, length, true );
	else
		out.add ( L"?" );

}

void loader::jvm::method_title ( const model& source, int32_t method, base::writer& out ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return;

	const method_info& item = source.methods [ static_cast < size_t > ( method ) ];

	class_title ( source, item.owner, out );
	out.add ( L"::" );
	put_utf8 ( source, item.owner, item.name, out, false );

}

void loader::jvm::access_text ( uint16_t access, bool method, base::writer& out ) {

	if ( access & 0x0001 )
		out.add ( L"public " );

	if ( access & 0x0002 )
		out.add ( L"private " );

	if ( access & 0x0004 )
		out.add ( L"protected " );

	if ( access & 0x0008 )
		out.add ( L"static " );

	if ( access & 0x0010 )
		out.add ( L"final " );

	if ( method && ( access & 0x0020 ) )
		out.add ( L"synchronized " );

	if ( !method && ( access & 0x0040 ) )
		out.add ( L"volatile " );

	if ( !method && ( access & 0x0080 ) )
		out.add ( L"transient " );

	if ( method && ( access & 0x0100 ) )
		out.add ( L"native " );

	if ( access & 0x0400 )
		out.add ( L"abstract " );

}

void loader::jvm::method_header ( const model& source, int32_t method, base::writer& out ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return;

	const method_info& item = source.methods [ static_cast < size_t > ( method ) ];
	const uint8_t* at = nullptr;
	uint32_t length = 0;

	access_text ( item.access, true, out );

	if ( !source.utf8 ( item.owner, item.descriptor, at, length ) || !length || *at != '(' ) {

		method_title ( source, method, out );

		return;

	}

	const uint8_t* end = at + length;
	const uint8_t* close = at;

	while ( close < end && *close != ')' )
		close++;

	if ( close >= end ) {

		method_title ( source, method, out );

		return;

	}

	const uint8_t* result = close + 1;

	if ( !source.same ( item.owner, item.name, "<init>" ) && !source.same ( item.owner, item.name, "<clinit>" ) ) {

		if ( descriptor_type ( result, end, out ) )
			out.add ( L' ' );

	}

	method_title ( source, method, out );
	out.add ( L'(' );
	at++;

	for ( int32_t i = 0; at < close && i < 256; i++ ) {

		if ( i )
			out.add ( L", " );

		if ( !descriptor_type ( at, close, out ) )
			break;

	}

	out.add ( L')' );

}

void loader::jvm::field_header ( const model& source, int32_t field, base::writer& out ) {

	if ( field < 0 || field >= source.fields.count ( ) )
		return;

	const field_info& item = source.fields [ static_cast < size_t > ( field ) ];
	const uint8_t* at = nullptr;
	uint32_t length = 0;

	access_text ( item.access, false, out );

	if ( source.utf8 ( item.owner, item.descriptor, at, length ) && descriptor_type ( at, at + length, out ) )
		out.add ( L' ' );

	put_utf8 ( source, item.owner, item.name, out, false );

}

bool loader::jvm::pool_comment ( const model& source, int32_t owner, uint32_t index, base::writer& out ) {

	const pool_entry* item = source.entry ( owner, index );

	if ( !item || !item->tag )
		return false;

	switch ( item->tag ) {

		case POOL_METHOD:
			out.add ( L"Method " );
			member_comment ( source, owner, *item, out );
			return true;

		case POOL_INTERFACE_METHOD:
			out.add ( L"InterfaceMethod " );
			member_comment ( source, owner, *item, out );
			return true;

		case POOL_FIELD:
			out.add ( L"Field " );
			member_comment ( source, owner, *item, out );
			return true;

		case POOL_CLASS: {

			const uint8_t* at = nullptr;
			uint32_t length = 0;

			out.add ( L"class " );

			if ( source.utf8 ( owner, item->a, at, length ) && length && at [ 0 ] == '[' ) {

				out.add ( L'"' );
				put_modified ( out, at, length, false );
				out.add ( L'"' );

			} else
				put_utf8 ( source, owner, item->a, out, false );

			return true;

		}

		case POOL_STRING: {

			const uint8_t* at = nullptr;
			uint32_t length = 0;

			out.add ( L"String " );

			if ( !source.utf8 ( owner, item->a, at, length ) )
				return true;

			base::writer text;

			put_modified ( text, at, length, false );

			for ( const wchar_t* c = text.text ( ); *c && out.size ( ) < 400; c++ ) {

				if ( *c == L'\n' )
					out.add ( L"\\n" );
				else if ( *c == L'\t' )
					out.add ( L"\\t" );
				else if ( *c == L'\r' )
					out.add ( L"\\r" );
				else
					out.add ( *c );

			}

			return true;

		}

		case POOL_INTEGER:
			out.add ( L"int " ).number ( static_cast < int32_t > ( source.u32 ( item->offset + 1 ) ) );
			return true;

		case POOL_LONG: {

			uint64_t value = ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 );

			out.add ( L"long " ).number ( static_cast < int64_t > ( value ) ).add ( L'l' );

			return true;

		}

		case POOL_FLOAT:
		case POOL_DOUBLE: {

			wchar_t text [ 48 ];
			double value = 0.0;

			if ( item->tag == POOL_FLOAT )
				value = static_cast < double > ( __builtin_bit_cast ( float, source.u32 ( item->offset + 1 ) ) );
			else
				value = __builtin_bit_cast ( double, ( static_cast < uint64_t > ( source.u32 ( item->offset + 1 ) ) << 32 ) | source.u32 ( item->offset + 5 ) );

			base::real_text ( value, item->tag == POOL_FLOAT, text, 48 );
			out.add ( item->tag == POOL_FLOAT ? L"float " : L"double " ).add ( text ).add ( item->tag == POOL_FLOAT ? L'f' : L'd' );

			return true;

		}

		case POOL_INVOKE_DYNAMIC:
		case POOL_DYNAMIC: {

			const pool_entry* pair = source.entry ( owner, item->b );

			out.add ( item->tag == POOL_DYNAMIC ? L"Dynamic #" : L"InvokeDynamic #" ).number ( item->a ).add ( L':' );

			if ( pair && pair->tag == POOL_NAME_TYPE ) {

				put_utf8 ( source, owner, pair->a, out, false );
				out.add ( L':' );
				put_utf8 ( source, owner, pair->b, out, false );

			}

			return true;

		}

		case POOL_HANDLE: {

			const pool_entry* target = source.entry ( owner, item->b );

			out.add ( L"MethodHandle " ).add ( item->a < 10 ? handle_kinds [ item->a ] : L"REF_?" ).add ( L' ' );

			if ( target && ( target->tag == POOL_METHOD || target->tag == POOL_INTERFACE_METHOD || target->tag == POOL_FIELD ) )
				member_comment ( source, owner, *target, out );

			return true;

		}

		case POOL_METHOD_TYPE:
			out.add ( L"MethodType " );
			put_utf8 ( source, owner, item->a, out, false );
			return true;

		case POOL_NAME_TYPE:
			out.add ( L"NameAndType " );
			put_utf8 ( source, owner, item->a, out, false );
			out.add ( L':' );
			put_utf8 ( source, owner, item->b, out, false );
			return true;

		case POOL_UTF8:
			out.add ( L"Utf8 " );
			put_utf8 ( source, owner, index, out, false );
			return true;

		case POOL_MODULE:
		case POOL_PACKAGE:
			out.add ( item->tag == POOL_MODULE ? L"Module " : L"Package " );
			put_utf8 ( source, owner, item->a, out, false );
			return true;

		default:
			return false;

	}

}

void loader::jvm::handler_text ( const model& source, int32_t owner, const handler& item, base::writer& out ) {

	if ( !item.type ) {

		out.add ( L"any" );

		return;

	}

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( source.class_name ( owner, item.type, at, length ) )
		put_modified ( out, at, length, false );
	else
		out.add ( L"#" ).number ( item.type );

}
