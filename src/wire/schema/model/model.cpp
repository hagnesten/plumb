#include "wire/schema/model/model.h"
#include "base/strings/strings.h"

const wchar_t* wire::proto_type_name ( proto_type type ) {

	static const wchar_t* const names [ 19 ] = { L"?", L"double", L"float", L"int64", L"uint64", L"int32", L"fixed64", L"fixed32", L"bool", L"string", L"group", L"message", L"bytes", L"uint32", L"enum", L"sfixed32", L"sfixed64", L"sint32", L"sint64" };
	int32_t index = static_cast < int32_t > ( type );

	return index >= 0 && index < 19 ? names [ index ] : L"?";

}

int32_t wire::find_message ( const proto_schema& schema, const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return -1;

	const wchar_t* bare = name [ 0 ] == L'.' ? name + 1 : name;

	for ( int32_t i = 0; i < schema.messages.count ( ); i++ ) {

		if ( base::same_text ( schema.messages [ static_cast < size_t > ( i ) ].full.get ( ), bare ) )
			return i;

	}

	for ( int32_t i = 0; i < schema.messages.count ( ); i++ ) {

		if ( base::same_text ( schema.messages [ static_cast < size_t > ( i ) ].name.get ( ), bare ) )
			return i;

	}

	return -1;

}

int32_t wire::find_enum ( const proto_schema& schema, const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return -1;

	const wchar_t* bare = name [ 0 ] == L'.' ? name + 1 : name;

	for ( int32_t i = 0; i < schema.enums.count ( ); i++ ) {

		if ( base::same_text ( schema.enums [ static_cast < size_t > ( i ) ].full.get ( ), bare ) )
			return i;

	}

	return -1;

}

const wire::proto_field* wire::message_field ( const proto_schema& schema, int32_t message, int32_t number ) {

	if ( message < 0 || message >= schema.messages.count ( ) )
		return nullptr;

	for ( const proto_field& item : schema.messages [ static_cast < size_t > ( message ) ].fields ) {

		if ( item.number == number )
			return &item;

	}

	return nullptr;

}