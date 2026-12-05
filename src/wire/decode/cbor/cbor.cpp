#include "wire/decode/cbor/cbor.h"
#include "wire/decode/reader/reader.h"

bool wire::cbor_argument ( const uint8_t* data, int32_t size, int32_t& at, uint8_t info, uint64_t& value ) {

	if ( info < 24 ) {

		value = info;

		return true;

	}

	if ( info > 27 )
		return false;

	int32_t width = 1 << ( info - 24 );

	if ( at + width > size )
		return false;

	value = 0;

	for ( int32_t i = 0; i < width; i++ )
		value = ( value << 8 ) | data [ at + i ];

	at += width;

	return true;

}

double wire::cbor_half ( uint16_t bits ) {

	int32_t exponent = ( bits >> 10 ) & 31;
	int32_t fraction = bits & 1023;
	double value = 0.0;

	if ( !exponent )
		value = fraction / 16777216.0;
	else if ( exponent == 31 )
		value = fraction ? __builtin_nan ( "" ) : __builtin_inf ( );
	else {

		value = 1.0 + fraction / 1024.0;

		for ( int32_t e = exponent - 15; e > 0; e-- )
			value *= 2.0;

		for ( int32_t e = exponent - 15; e < 0; e++ )
			value *= 0.5;

	}

	return ( bits & 0x8000 ) ? -value : value;

}

bool wire::cbor_item ( const uint8_t* data, int32_t size, int32_t& at, int32_t depth, const wchar_t* label, decoded& out, int32_t& strings, base::writer* key ) {

	if ( at >= size || depth > decode_depth )
		return false;

	int32_t begin = at;
	uint8_t lead = data [ at++ ];
	uint8_t major = lead >> 5;
	uint8_t info = lead & 31;
	base::writer value;
	uint64_t argument = 0;
	bool endless = info == 31;

	if ( !endless && !cbor_argument ( data, size, at, info, argument ) )
		return false;

	if ( endless && ( major == 0 || major == 1 || major == 6 ) )
		return false;

	switch ( major ) {

		case 0:
			value.grouped ( argument );
			break;

		case 1:
			value.add ( L"-" ).grouped ( argument + 1 );
			break;

		case 2:
		case 3: {

			if ( endless ) {

				value.add ( major == 2 ? L"bytes in chunks" : L"text in chunks" );

				while ( at < size && data [ at ] != 0xFF ) {

					uint8_t part = data [ at++ ];
					uint64_t length = 0;

					if ( ( part >> 5 ) != major || !cbor_argument ( data, size, at, part & 31, length ) || length > static_cast < uint64_t > ( size - at ) )
						return false;

					at += static_cast < int32_t > ( length );

				}

				if ( at >= size )
					return false;

				at++;

				break;

			}

			if ( argument > static_cast < uint64_t > ( size - at ) )
				return false;

			int32_t length = static_cast < int32_t > ( argument );

			if ( major == 3 ) {

				if ( !valid_utf8 ( data + at, length ) )
					return false;

				quote_bytes ( data + at, length, value );
				strings++;

			} else {

				value.number ( length ).add ( length == 1 ? L" byte: " : L" bytes: " );
				hex_bytes ( data + at, length, value );

			}

			at += length;

			break;

		}

		case 4:
		case 5: {

			bool map = major == 5;

			if ( !endless && argument > static_cast < uint64_t > ( size - at ) )
				return false;

			if ( endless )
				value.add ( map ? L"map, open length" : L"array, open length" );
			else
				value.add ( map ? L"map, " : L"array, " ).number ( static_cast < int64_t > ( argument ) ).add ( map ? ( argument == 1 ? L" entry" : L" entries" ) : ( argument == 1 ? L" item" : L" items" ) );

			int32_t slot = out.nodes.count ( );

			add_node ( out, depth, label, value.text ( ), begin, 0 );

			for ( uint64_t i = 0; endless || i < argument; i++ ) {

				if ( endless ) {

					if ( at >= size )
						return false;

					if ( data [ at ] == 0xFF ) {

						at++;

						break;

					}

				}

				base::writer name;

				if ( map ) {

					decoded keys;

					if ( !cbor_item ( data, size, at, depth + 1, L"key", keys, strings, &name ) )
						return false;

				} else
					name.add ( L"[" ).number ( static_cast < int64_t > ( i ) ).add ( L"]" );

				if ( !cbor_item ( data, size, at, depth + 1, name.text ( ), out, strings, nullptr ) )
					return false;

			}

			out.nodes [ static_cast < size_t > ( slot ) ].length = at - begin;

			if ( key )
				key->add ( map ? L"{map}" : L"[array]" );

			return true;

		}

		case 6: {

			base::writer tag;

			tag.add ( label ).add ( L" tag " ).number ( static_cast < int64_t > ( argument ) );

			return cbor_item ( data, size, at, depth, tag.text ( ), out, strings, key );

		}

		default: {

			if ( info == 20 )
				value.add ( L"false" );
			else if ( info == 21 )
				value.add ( L"true" );
			else if ( info == 22 )
				value.add ( L"null" );
			else if ( info == 23 )
				value.add ( L"undefined" );
			else if ( info == 25 )
				value.fixed ( cbor_half ( static_cast < uint16_t > ( argument ) ), 4 );
			else if ( info == 26 ) {

				uint32_t bits = static_cast < uint32_t > ( argument );
				float real = 0.0f;

				__builtin_memcpy ( &real, &bits, 4 );
				value.fixed ( real, 6 );

			} else if ( info == 27 ) {

				double real = 0.0;

				__builtin_memcpy ( &real, &argument, 8 );
				value.fixed ( real, 6 );

			} else if ( info < 24 || info == 24 )
				value.add ( L"simple " ).number ( static_cast < int64_t > ( argument ) );
			else
				return false;

			break;

		}

	}

	if ( key ) {

		key->add ( value.text ( ) );

		return true;

	}

	add_node ( out, depth, label, value.text ( ), begin, at - begin );

	return true;

}

bool wire::decode_cbor ( const uint8_t* data, int32_t size, decoded& out ) {

	int32_t at = 0;
	int32_t strings = 0;

	out.kind = format::CBOR;
	out.nodes.clear ( );

	if ( size < 2 )
		return false;

	uint8_t major = data [ 0 ] >> 5;

	if ( ( major != 4 && major != 5 && major != 6 ) || !cbor_item ( data, size, at, 0, L"root", out, strings, nullptr ) || at != size )
		return false;

	out.score = ( major == 5 ? 28 : 18 ) + ( strings > 8 ? 16 : strings * 2 );

	return true;

}