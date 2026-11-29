#include "idc/values/values.h"

idc::value::value ( const value& other ) : type ( other.type ), number ( other.number ), real ( other.real ), text ( other.text ), object ( other.object ) {

	if ( text )
		text->uses++;

	if ( object )
		object->uses++;

}

idc::value::value ( value&& other ) noexcept : type ( other.type ), number ( other.number ), real ( other.real ), text ( other.text ), object ( other.object ) {

	other.text = nullptr;
	other.object = nullptr;
	other.type = kind::LONG;

}

idc::value& idc::value::operator= ( const value& other ) {

	if ( this == &other )
		return *this;

	if ( other.text )
		other.text->uses++;

	if ( other.object )
		other.object->uses++;

	release ( );
	type = other.type;
	number = other.number;
	real = other.real;
	text = other.text;
	object = other.object;

	return *this;

}

idc::value& idc::value::operator= ( value&& other ) noexcept {

	if ( this == &other )
		return *this;

	release ( );
	type = other.type;
	number = other.number;
	real = other.real;
	text = other.text;
	object = other.object;
	other.text = nullptr;
	other.object = nullptr;
	other.type = kind::LONG;

	return *this;

}

idc::value::~value ( ) {

	release ( );

}

void idc::value::release ( ) {

	if ( text && --text->uses == 0 )
		delete text;

	if ( object && --object->uses == 0 )
		delete object;

	text = nullptr;
	object = nullptr;

}

const wchar_t* idc::value::chars ( ) const {

	return text && !text->chars.empty ( ) ? text->chars.data ( ) : L"";

}

int32_t idc::value::length ( ) const {

	return text ? text->chars.count ( ) : 0;

}

idc::value idc::make_long ( int64_t number ) {

	value made;

	made.type = kind::LONG;
	made.number = number;

	return made;

}

idc::value idc::make_real ( const base::extended& real ) {

	value made;

	made.type = kind::REAL;
	made.real = real;

	return made;

}

idc::value idc::make_text ( const wchar_t* chars, int32_t length ) {

	value made;

	if ( length < 0 ) {

		length = 0;

		while ( chars && chars [ length ] )
			length++;

	}

	made.type = kind::TEXT;
	made.text = new text_data ( );
	made.text->chars.reserve ( static_cast < size_t > ( length + 1 ) );

	for ( int32_t i = 0; i < length; i++ )
		made.text->chars.push ( chars [ i ] );

	return made;

}

idc::value idc::make_object ( int32_t owner ) {

	value made;

	made.type = kind::OBJECT;
	made.object = new object_data ( );
	made.object->owner = owner;

	return made;

}

idc::value idc::make_function ( int64_t index ) {

	value made;

	made.type = kind::FUNCTION;
	made.number = index;

	return made;

}

idc::value idc::make_reference ( int64_t slot ) {

	value made;

	made.type = kind::REFERENCE;
	made.number = slot;

	return made;

}

idc::value idc::make_empty ( ) {

	value made;

	made.type = kind::EMPTY;

	return made;

}

bool idc::same_key ( const value& a, const value& b ) {

	return compare_keys ( a, b ) == 0;

}

int32_t idc::compare_keys ( const value& a, const value& b ) {

	if ( a.type != b.type )
		return a.type == kind::LONG ? -1 : 1;

	if ( a.type == kind::LONG )
		return a.number < b.number ? -1 : ( a.number > b.number ? 1 : 0 );

	int32_t left = a.length ( );
	int32_t right = b.length ( );
	const wchar_t* x = a.chars ( );
	const wchar_t* y = b.chars ( );

	for ( int32_t i = 0; i < left && i < right; i++ ) {

		if ( x [ i ] != y [ i ] )
			return x [ i ] < y [ i ] ? -1 : 1;

	}

	return left < right ? -1 : ( left > right ? 1 : 0 );

}

int32_t idc::find_attribute ( const object_data* object, const value& key, bool& found ) {

	int32_t low = 0;
	int32_t high = object->attributes.count ( );

	found = false;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;
		int32_t order = compare_keys ( object->attributes [ static_cast < size_t > ( middle ) ].key, key );

		if ( order == 0 ) {

			found = true;

			return middle;

		}

		if ( order < 0 )
			low = middle + 1;
		else
			high = middle;

	}

	return low;

}

idc::value* idc::get_attribute ( object_data* object, const value& key ) {

	bool found = false;
	int32_t at = find_attribute ( object, key, found );

	return found ? &object->attributes [ static_cast < size_t > ( at ) ].item : nullptr;

}

void idc::set_attribute ( object_data* object, const value& key, const value& item ) {

	bool found = false;
	int32_t at = find_attribute ( object, key, found );

	if ( found ) {

		object->attributes [ static_cast < size_t > ( at ) ].item = item;

		return;

	}

	attribute made;

	made.key = key;
	made.item = item;
	object->attributes.insert ( static_cast < size_t > ( at ), made );

}

bool idc::remove_attribute ( object_data* object, const value& key ) {

	bool found = false;
	int32_t at = find_attribute ( object, key, found );

	if ( found )
		object->attributes.remove_at ( static_cast < size_t > ( at ) );

	return found;

}

idc::value idc::key_of ( const wchar_t* name ) {

	return make_text ( name );

}
