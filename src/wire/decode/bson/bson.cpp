#include "wire/decode/bson/bson.h"
#include "wire/decode/reader/reader.h"

bool wire::bson_document ( const uint8_t* data, int32_t size, int32_t offset, int32_t depth, bool array, const wchar_t* label, decoded& out ) {

	if ( size < 5 || depth > decode_depth )
		return false;

	uint32_t total = load_u32 ( data, false );

	if ( total != static_cast < uint32_t > ( size ) || data [ size - 1 ] != 0 )
		return false;

	int32_t slot = out.nodes.count ( );
	int32_t at = 4;
	int32_t count = 0;

	add_node ( out, depth, label, L"", offset, size );

	while ( at < size - 1 ) {

		int32_t begin = at;
		uint8_t type = data [ at++ ];
		int32_t name_start = at;

		while ( at < size && data [ at ] )
			at++;

		if ( at >= size - 1 )
			return false;

		base::text name;

		text_from_utf8 ( data + name_start, at - name_start, name );
		at++;

		base::writer value;
		int32_t room = size - 1 - at;
		int32_t used = 0;

		auto string_at = [ & ] ( int32_t from, int32_t& length ) {

			if ( from + 4 > size - 1 )
				return false;

			uint32_t declared = load_u32 ( data + from, false );

			if ( declared < 1 || declared > static_cast < uint32_t > ( size - 1 - from - 4 ) || data [ from + 4 + static_cast < int32_t > ( declared ) - 1 ] != 0 )
				return false;

			length = static_cast < int32_t > ( declared );

			return true;

		};

		switch ( type ) {

			case 0x01: {

				if ( room < 8 )
					return false;

				double real = 0.0;

				__builtin_memcpy ( &real, data + at, 8 );
				value.fixed ( real, 6 );
				used = 8;

				break;

			}

			case 0x02:
			case 0x0D:
			case 0x0E: {

				int32_t length = 0;

				if ( !string_at ( at, length ) )
					return false;

				quote_bytes ( data + at + 4, length - 1, value );
				used = 4 + length;

				break;

			}

			case 0x03:
			case 0x04: {

				if ( room < 5 )
					return false;

				uint32_t inner = load_u32 ( data + at, false );

				if ( inner < 5 || inner > static_cast < uint32_t > ( room ) )
					return false;

				if ( !bson_document ( data + at, static_cast < int32_t > ( inner ), offset + at, depth + 1, type == 0x04, name.get ( ), out ) )
					return false;

				at += static_cast < int32_t > ( inner );
				count++;

				continue;

			}

			case 0x05: {

				if ( room < 5 )
					return false;

				uint32_t length = load_u32 ( data + at, false );

				if ( length > static_cast < uint32_t > ( room - 5 ) )
					return false;

				value.add ( L"binary subtype " ).number ( data [ at + 4 ] ).add ( L", " ).number ( length ).add ( L" bytes: " );
				hex_bytes ( data + at + 5, static_cast < int32_t > ( length ), value );
				used = 5 + static_cast < int32_t > ( length );

				break;

			}

			case 0x06: value.add ( L"undefined" ); break;
			case 0x0A: value.add ( L"null" ); break;
			case 0x7F: value.add ( L"max key" ); break;
			case 0xFF: value.add ( L"min key" ); break;

			case 0x07: {

				if ( room < 12 )
					return false;

				value.add ( L"ObjectId(" );

				for ( int32_t i = 0; i < 12; i++ )
					value.hex ( data [ at + i ], 2 );

				value.add ( L")" );
				used = 12;

				break;

			}

			case 0x08: {

				if ( room < 1 || data [ at ] > 1 )
					return false;

				value.add ( data [ at ] ? L"true" : L"false" );
				used = 1;

				break;

			}

			case 0x09:
			case 0x11:
			case 0x12: {

				if ( room < 8 )
					return false;

				int64_t number = static_cast < int64_t > ( load_u64 ( data + at, false ) );

				if ( type == 0x09 )
					value.add ( L"datetime " );
				else if ( type == 0x11 )
					value.add ( L"timestamp " );

				value.number ( number );
				used = 8;

				break;

			}

			case 0x10: {

				if ( room < 4 )
					return false;

				value.number ( static_cast < int32_t > ( load_u32 ( data + at, false ) ) );
				used = 4;

				break;

			}

			case 0x13: {

				if ( room < 16 )
					return false;

				value.add ( L"decimal128 " );
				hex_bytes ( data + at, 16, value );
				used = 16;

				break;

			}

			case 0x0B: {

				int32_t p = at;

				for ( int32_t part = 0; part < 2; part++ ) {

					while ( p < size - 1 && data [ p ] )
						p++;

					if ( p >= size - 1 )
						return false;

					p++;

				}

				value.add ( L"regex " );
				quote_bytes ( data + at, p - at - 1, value );
				used = p - at;

				break;

			}

			default: return false;

		}

		at += used;

		if ( at > size - 1 )
			return false;

		add_node ( out, depth + 1, name.get ( ), value.text ( ), offset + begin, at - begin );
		count++;

	}

	if ( at != size - 1 )
		return false;

	base::writer summary;

	summary.add ( array ? L"array, " : L"document, " ).number ( count ).add ( count == 1 ? ( array ? L" item" : L" field" ) : ( array ? L" items" : L" fields" ) );
	out.nodes [ static_cast < size_t > ( slot ) ].value.set ( summary.text ( ) );

	return true;

}

bool wire::decode_bson ( const uint8_t* data, int32_t size, decoded& out ) {

	out.kind = format::BSON;
	out.nodes.clear ( );

	if ( !bson_document ( data, size, 0, 0, false, L"root", out ) )
		return false;

	out.score = 70;

	return true;

}