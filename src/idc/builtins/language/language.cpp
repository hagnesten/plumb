#include "idc/builtins/language/language.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

idc::value idc::attribute_name ( const value& key ) {

	if ( key.is_text ( ) )
		return key;

	base::list < wchar_t > digits;

	append_signed ( digits, key.number );

	return make_text ( digits.data ( ), digits.count ( ) );

}

idc::value idc::attribute_key ( const value& name ) {

	if ( name.is_long ( ) )
		return name;

	if ( name.is_real ( ) )
		return make_long ( to_long ( name ) );

	int32_t length = name.length ( );
	const wchar_t* chars = name.chars ( );
	bool digits = length > 0 && length < 19;

	for ( int32_t i = 0; i < length && digits; i++ )
		digits = ( chars [ i ] >= L'0' && chars [ i ] <= L'9' ) || ( i == 0 && chars [ i ] == L'-' && length > 1 );

	if ( digits )
		return make_long ( parse_long ( chars, length, 10 ) );

	return name;

}

bool idc::engine::call_builtin ( const node& at, int32_t entry, value* args, int32_t count, value& result ) {

	const builtin_entry& item = builtin_table [ entry ];

	if ( count < item.low || count > item.high ) {

		base::writer message;

		message.add ( L"Bad number of arguments for function '" ).add ( item.name ).add ( L"'" );

		return fail ( at, message.text ( ) );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		if ( args [ i ].type == kind::REFERENCE ) {

			value* target = follow ( slot_at ( args [ i ].number ) );
			value copy = target && target->type != kind::REFERENCE ? *target : make_long ( 0 );

			args [ i ] = copy;

		}

	}

	builtin_call call;

	call.owner = this;
	call.at = &at;
	call.args = args;
	call.count = count;
	call.result = &result;
	call.id = item.id;
	call.name = item.name;
	result = make_long ( 0 );

	bool handled = false;

	switch ( item.group ) {

		case builtin_group::LANGUAGE: handled = builtin_language ( call ); break;
		case builtin_group::OUTPUT: handled = builtin_output ( call ); break;
		case builtin_group::STRINGS: handled = builtin_strings ( call ); break;
		case builtin_group::DATABASE: handled = builtin_database ( call ); break;
		case builtin_group::CODE: handled = builtin_code ( call ); break;

		case builtin_group::REFUSED: {

			base::writer message;

			message.add ( L"'" ).add ( item.name ).add ( L"' runs code from outside the script, which isn't allowed in Plumb." );

			return fail ( at, message.text ( ) );

		}

	}

	if ( !handled && !raising ) {

		base::writer message;

		message.add ( L"The IDC function '" ).add ( item.name ).add ( L"' is not supported in Plumb." );

		return fail ( at, message.text ( ) );

	}

	return !raising;

}

bool idc::engine::builtin_language ( builtin_call& call ) {

	const value* args = call.args;

	switch ( call.id ) {

		case code::VALUE_IS_STRING: call.give_long ( args [ 0 ].is_text ( ) ); return true;
		case code::VALUE_IS_LONG: call.give_long ( args [ 0 ].is_long ( ) ); return true;
		case code::VALUE_IS_FLOAT: call.give_long ( args [ 0 ].is_real ( ) ); return true;
		case code::VALUE_IS_OBJECT: call.give_long ( args [ 0 ].is_object ( ) ); return true;
		case code::VALUE_IS_FUNC: call.give_long ( args [ 0 ].type == kind::FUNCTION ); return true;
		case code::VALUE_IS_PVOID: call.give_long ( 0 ); return true;
		case code::VALUE_IS_INT64: call.give_long ( 0 ); return true;

		case code::TYPE_OF: {

			const wchar_t* names [ ] = { L"long", L"float", L"string", L"object", L"function", L"reference", L"void" };

			call.give_text ( names [ static_cast < int32_t > ( args [ 0 ].type ) ] );

			return true;

		}

		case code::TO_LONG:

			if ( args [ 0 ].is_object ( ) )
				return fail ( *call.at, L"IDC type conversion error" );

			if ( args [ 0 ].is_real ( ) ) {

				int64_t whole = 0;

				if ( !base::extended_to_long ( args [ 0 ].real, whole ) )
					return fail ( *call.at, L"Floating point value doesn't fit into 32bit long integer" );

				call.give_long ( whole );

				return true;

			}

			call.give_long ( to_long ( args [ 0 ] ) );

			return true;

		case code::TO_FLOAT:

			if ( args [ 0 ].is_object ( ) )
				return fail ( *call.at, L"IDC type conversion error" );

			call.give_real ( to_real ( args [ 0 ] ) );

			return true;

		case code::TO_CHAR: {

			wchar_t c = args [ 0 ].is_text ( ) ? ( args [ 0 ].length ( ) ? args [ 0 ].chars ( ) [ 0 ] : 0 ) : static_cast < wchar_t > ( to_long ( args [ 0 ] ) & 0xFF );

			call.give_text ( &c, c ? 1 : 0 );

			return true;

		}

		case code::MAKE_OBJECT:
			*call.result = make_object ( -1 );
			return true;

		case code::HAS_ATTR:
		case code::GET_ATTR:
		case code::SET_ATTR:
		case code::DEL_ATTR: {

			if ( !args [ 0 ].is_object ( ) )
				return fail ( *call.at, L"The first argument must be an object." );

			value key = attribute_key ( args [ 1 ] );
			object_data* object = args [ 0 ].object;

			if ( call.id == code::HAS_ATTR ) {

				bool found = false;

				find_attribute ( object, key, found );
				call.give_long ( found );

			} else if ( call.id == code::GET_ATTR ) {

				value* found = get_attribute ( object, key );

				if ( !found ) {

					base::list < wchar_t > message;
					value name = attribute_name ( key );

					append ( message, L"No such attribute: " );
					class_name ( args [ 0 ], message );
					message.push ( L'.' );
					append ( message, name.chars ( ), name.length ( ) );

					return fail_text ( *call.at, message );

				}

				*call.result = *found;

			} else if ( call.id == code::SET_ATTR ) {

				set_attribute ( object, key, args [ 2 ] );
				call.give_long ( 1 );

			} else
				call.give_long ( remove_attribute ( object, key ) );

			return true;

		}

		case code::FIRST_ATTR:
		case code::LAST_ATTR:
		case code::NEXT_ATTR:
		case code::PREV_ATTR: {

			if ( !args [ 0 ].is_object ( ) )
				return fail ( *call.at, L"The first argument must be an object." );

			const object_data* object = args [ 0 ].object;
			int32_t total = object->attributes.count ( );
			int32_t pick = -1;

			if ( call.id == code::FIRST_ATTR )
				pick = total ? 0 : -1;
			else if ( call.id == code::LAST_ATTR )
				pick = total - 1;
			else {

				bool found = false;
				int32_t at = find_attribute ( object, attribute_key ( args [ 1 ] ), found );

				pick = call.id == code::NEXT_ATTR ? ( found ? at + 1 : at ) : at - 1;

			}

			if ( pick < 0 || pick >= total ) {

				call.give_long ( 0 );

				return true;

			}

			*call.result = attribute_name ( object->attributes [ static_cast < size_t > ( pick ) ].key );

			return true;

		}

		case code::QEXIT:
			stopped = true;
			raising = true;
			thrown = value ( );
			return true;

		case code::IS_CODE: call.give_long ( ( call.number ( 0 ) & 0x600 ) == 0x600 ); return true;
		case code::IS_DATA: call.give_long ( ( call.number ( 0 ) & 0x600 ) == 0x400 ); return true;

		case code::IS_DATA_TYPE: {

			static const wchar_t* const names [ 14 ] = { L"is_byte", L"isByte", L"is_word", L"isWord", L"is_dword", L"isDwrd", L"is_qword", L"isQwrd", L"is_float", L"isFloat", L"is_double", L"isDouble", L"is_strlit", L"isASCII" };
			static const int64_t types [ 7 ] = { 0, 0x10000000, 0x20000000, 0x30000000, 0x80000000ll, 0x90000000ll, 0x50000000 };
			int64_t wanted = 0;

			for ( int32_t i = 0; i < 14; i++ ) {

				if ( base::same_text ( call.name, names [ i ] ) )
					wanted = types [ i / 2 ];

			}

			int64_t flags = call.number ( 0 );

			call.give_long ( ( flags & 0x600 ) == 0x400 && ( flags & 0xF0000000ll ) == wanted );

			return true;

		}
		case code::IS_TAIL: call.give_long ( ( call.number ( 0 ) & 0x600 ) == 0x200 ); return true;
		case code::IS_UNKNOWN: call.give_long ( ( call.number ( 0 ) & 0x600 ) == 0 ); return true;
		case code::IS_HEAD: call.give_long ( ( call.number ( 0 ) & 0x400 ) != 0 ); return true;
		case code::HAS_VALUE: call.give_long ( ( call.number ( 0 ) & 0x100 ) != 0 ); return true;
		case code::BYTE_VALUE: call.give_long ( call.number ( 0 ) & 0xFF ); return true;
		case code::IS_FLOW: call.give_long ( ( call.number ( 0 ) & 0x10000 ) != 0 ); return true;
		case code::HAS_NAME: call.give_long ( ( call.number ( 0 ) & 0x4000 ) != 0 ); return true;
		case code::HAS_USER_NAME: call.give_long ( ( call.number ( 0 ) & 0xC000 ) == 0x4000 ); return true;
		case code::HAS_COMMENT: call.give_long ( ( call.number ( 0 ) & 0x800 ) != 0 ); return true;
		case code::HAS_XREF: call.give_long ( ( call.number ( 0 ) & 0x1000 ) != 0 ); return true;

		default:
			return false;

	}

}
