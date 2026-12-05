#include "wire/decode/json/json.h"
#include "wire/decode/reader/reader.h"
#include "base/strings/strings.h"

void wire::json_nodes ( const json::value& item, int32_t depth, const wchar_t* label, decoded& out ) {

	base::writer value;

	switch ( item.kind ) {

		case json::type::NONE: value.add ( L"null" ); break;
		case json::type::BOOLEAN: value.add ( item.flag ? L"true" : L"false" ); break;

		case json::type::NUMBER: {

			double whole = static_cast < double > ( static_cast < int64_t > ( item.number ) );

			if ( whole == item.number && item.number < 9e15 && item.number > -9e15 )
				value.number ( static_cast < int64_t > ( item.number ) );
			else
				value.fixed ( item.number, 6 );

			break;

		}

		case json::type::STRING: {

			int32_t length = item.text.empty ( ) ? 0 : item.text.count ( ) - 1;

			quote_bytes ( reinterpret_cast < const uint8_t* > ( item.string ( ) ), length, value );

			break;

		}

		case json::type::ARRAY:
		case json::type::OBJECT: {

			bool object = item.kind == json::type::OBJECT;
			int32_t count = item.items.count ( );

			value.add ( object ? L"object, " : L"array, " ).number ( count ).add ( object ? ( count == 1 ? L" key" : L" keys" ) : ( count == 1 ? L" item" : L" items" ) );
			add_node ( out, depth, label, value.text ( ), 0, 0 );

			if ( depth >= decode_depth )
				return;

			for ( int32_t i = 0; i < count; i++ ) {

				base::writer name;

				if ( object && i < item.keys.count ( ) ) {

					base::text key;
					const base::list < char >& raw = item.keys [ static_cast < size_t > ( i ) ];

					text_from_utf8 ( reinterpret_cast < const uint8_t* > ( raw.data ( ) ), raw.empty ( ) ? 0 : base::text_length ( raw.data ( ) ), key );
					name.add ( key.get ( ) );

				} else
					name.add ( L"[" ).number ( i ).add ( L"]" );

				json_nodes ( item.items [ static_cast < size_t > ( i ) ], depth + 1, name.text ( ), out );

			}

			return;

		}

	}

	add_node ( out, depth, label, value.text ( ), 0, 0 );

}

bool wire::decode_json ( const uint8_t* data, int32_t size, decoded& out ) {

	out.kind = format::JSON;
	out.nodes.clear ( );

	int32_t at = 0;

	while ( at < size && ( data [ at ] == ' ' || data [ at ] == '\r' || data [ at ] == '\n' || data [ at ] == '\t' ) )
		at++;

	if ( at >= size || ( data [ at ] != '{' && data [ at ] != '[' ) )
		return false;

	json::value root;

	if ( !json::parse ( reinterpret_cast < const char* > ( data ), static_cast < size_t > ( size ), root ) )
		return false;

	json_nodes ( root, 0, L"root", out );

	for ( node& item : out.nodes ) {

		item.start = 0;
		item.length = size;

	}

	out.score = 60;

	return true;

}