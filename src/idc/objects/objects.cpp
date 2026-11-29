#include "idc/objects/objects.h"
#include "idc/convert/convert.h"
#include "idc/builtins/language/language.h"

bool idc::engine::slice_bounds ( int32_t length, const value* from, const value* to, int32_t& start, int32_t& end ) const {

	int64_t low = from ? to_long ( *from ) : 0;
	int64_t high = to ? to_long ( *to ) : length;

	if ( low < 0 )
		low += length;

	if ( high < 0 )
		high += length;

	low = low < 0 ? 0 : ( low > length ? length : low );
	high = high < 0 ? 0 : ( high > length ? length : high );

	if ( low > high )
		low = high;

	start = static_cast < int32_t > ( low );
	end = static_cast < int32_t > ( high );

	return true;

}

idc::value idc::engine::index_of ( const node& at, const value& target, const value& index ) {

	if ( target.is_text ( ) ) {

		int64_t spot = to_long ( index );
		int32_t length = target.length ( );

		if ( spot < 0 )
			spot += length;

		if ( spot < 0 || spot >= length )
			return make_text ( L"", 0 );

		return make_text ( target.chars ( ) + spot, 1 );

	}

	if ( target.is_object ( ) )
		return member ( at, target, attribute_key ( index ) );

	fail ( at, L"Only strings and objects can be indexed." );

	return value ( );

}

idc::value idc::engine::slice_of ( const node& at, const value& target, const value* from, const value* to ) {

	if ( target.is_text ( ) ) {

		int32_t start = 0;
		int32_t end = 0;

		slice_bounds ( target.length ( ), from, to, start, end );

		return make_text ( target.chars ( ) + start, end - start );

	}

	if ( target.is_object ( ) ) {

		int64_t low = from ? to_long ( *from ) : static_cast < int64_t > ( 0x8000000000000000ull );
		int64_t high = to ? to_long ( *to ) : 0x7FFFFFFFFFFFFFFFll;
		value made = make_object ( -1 );

		for ( const attribute& entry : target.object->attributes ) {

			if ( entry.key.is_long ( ) && entry.key.number >= low && entry.key.number < high )
				set_attribute ( made.object, entry.key, entry.item );

		}

		return made;

	}

	fail ( at, L"Only strings and objects can be sliced." );

	return value ( );

}

idc::value idc::engine::member ( const node& at, const value& object, const value& key ) {

	if ( !object.is_object ( ) ) {

		fail ( at, L"Attributes belong to objects, and this isn't an object." );

		return value ( );

	}

	value* found = get_attribute ( object.object, key );

	if ( found )
		return *found;

	if ( object.object->owner >= 0 ) {

		int32_t hook = find_method ( object.object->owner, intern ( L"__getattr__", 11 ) );

		if ( hook >= 0 && hook != function_now ) {

			value args [ 1 ] = { key.is_text ( ) ? key : text_of ( key ) };

			if ( key.is_long ( ) ) {

				base::list < wchar_t > digits;

				append_signed ( digits, key.number );
				args [ 0 ] = make_text ( digits.data ( ), digits.count ( ) );

			}

			return call_user ( at, hook, args, 1, &object );

		}

	}

	base::list < wchar_t > message;

	append ( message, L"No such attribute: " );
	class_name ( object, message );
	message.push ( L'.' );

	if ( key.is_long ( ) )
		append_signed ( message, key.number );
	else
		append ( message, key.chars ( ), key.length ( ) );

	fail_text ( at, message );

	return value ( );

}

bool idc::engine::set_member ( const node& at, const value& object, const value& key, const value& item ) {

	if ( !object.is_object ( ) )
		return fail ( at, L"Attributes belong to objects, and this isn't an object." );

	if ( object.object->owner >= 0 && key.is_text ( ) ) {

		int32_t hook = find_method ( object.object->owner, intern ( L"__setattr__", 11 ) );

		if ( hook >= 0 && hook != function_now ) {

			value args [ 2 ] = { key, item };

			call_user ( at, hook, args, 2, &object );

			return !raising;

		}

	}

	set_attribute ( object.object, key, item );

	return true;

}

idc::value idc::engine::method_call ( const node& at ) {

	value object = evaluate ( at.a );

	if ( raising )
		return value ( );

	base::list < value > args;

	if ( !evaluate_arguments ( at, args ) )
		return value ( );

	if ( !object.is_object ( ) ) {

		base::writer message;

		message.add ( L"Methods belong to objects, and this isn't one, so ." ).add ( name_of ( at.text ) ).add ( L"() can't be called." );
		fail ( at, message.text ( ) );

		return value ( );

	}

	int32_t method = object.object->owner >= 0 ? find_method ( object.object->owner, at.text ) : -1;

	if ( method >= 0 ) {

		const function_def& item = functions [ static_cast < size_t > ( method ) ];
		int32_t required = 0;

		for ( int32_t i = 0; i < item.param_count; i++ ) {

			if ( items [ static_cast < size_t > ( item.defaults + i ) ] < 0 )
				required = i + 1;

		}

		if ( args.count ( ) < required || args.count ( ) > item.param_count ) {

			base::list < wchar_t > message;

			append ( message, L"Bad number of arguments for function '" );
			function_label ( method, message );
			message.push ( L'\'' );
			fail_text ( at, message );

			return value ( );

		}

		return call_user ( at, method, args.data ( ), args.count ( ), &object );

	}

	value* held = get_attribute ( object.object, key_of ( name_of ( at.text ) ) );

	if ( held && held->type == kind::FUNCTION ) {

		value callee = *held;

		return call_value ( at, callee, args.data ( ), args.count ( ) );

	}

	base::list < wchar_t > message;

	append ( message, L"No such method: " );
	class_name ( object, message );
	message.push ( L'.' );
	append ( message, name_of ( at.text ) );
	fail_text ( at, message );

	return value ( );

}

idc::value idc::engine::scoped_call ( const node& at ) {

	base::list < value > args;

	if ( !evaluate_arguments ( at, args ) )
		return value ( );

	value self = args [ 0 ];

	if ( !self.is_object ( ) ) {

		fail ( at, L"The first argument of a full method call must be the object ('this')." );

		return value ( );

	}

	return call_user ( at, static_cast < int32_t > ( at.number ), args.data ( ) + 1, args.count ( ) - 1, &self );

}
