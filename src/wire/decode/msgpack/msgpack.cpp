#include "wire/decode/msgpack/msgpack.h"
#include "wire/decode/reader/reader.h"

bool wire::msgpack_scalar_text ( const uint8_t* data, int32_t size, int32_t at, base::writer& text ) {

	if ( at >= size )
		return false;

	uint8_t lead = data [ at ];

	if ( lead <= 0x7F ) {

		text.number ( lead );

		return true;

	}

	if ( lead >= 0xE0 ) {

		text.number ( static_cast < int8_t > ( lead ) );

		return true;

	}

	int32_t length = -1;
	int32_t skip = 0;

	if ( lead >= 0xA0 && lead <= 0xBF ) {

		length = lead & 0x1F;
		skip = 1;

	} else if ( lead == 0xD9 && at + 2 <= size ) {

		length = data [ at + 1 ];
		skip = 2;

	} else if ( lead == 0xDA && at + 3 <= size ) {

		length = load_u16 ( data + at + 1, true );
		skip = 3;

	}

	if ( length >= 0 && at + skip + length <= size ) {

		quote_bytes ( data + at + skip, length, text );

		return true;

	}

	if ( lead >= 0xCC && lead <= 0xCF ) {

		int32_t width = 1 << ( lead - 0xCC );

		if ( at + 1 + width > size )
			return false;

		uint64_t value = 0;

		for ( int32_t i = 0; i < width; i++ )
			value = ( value << 8 ) | data [ at + 1 + i ];

		text.grouped ( value );

		return true;

	}

	return false;

}

bool wire::msgpack_item ( const uint8_t* data, int32_t size, int32_t& at, int32_t depth, const wchar_t* label, decoded& out, int32_t& strings ) {

	if ( at >= size || depth > decode_depth )
		return false;

	int32_t begin = at;
	uint8_t lead = data [ at++ ];
	base::writer value;

	auto need = [ & ] ( int32_t count ) {

		return at + count <= size;

	};

	auto big = [ & ] ( int32_t width ) {

		uint64_t result = 0;

		for ( int32_t i = 0; i < width; i++ )
			result = ( result << 8 ) | data [ at + i ];

		at += width;

		return result;

	};

	int32_t children = -1;
	bool map = false;
	int32_t length = -1;
	int32_t kind = 0;

	if ( lead <= 0x7F )
		value.number ( lead );
	else if ( lead >= 0xE0 )
		value.number ( static_cast < int8_t > ( lead ) );
	else if ( lead >= 0x80 && lead <= 0x8F ) {

		children = lead & 15;
		map = true;

	} else if ( lead >= 0x90 && lead <= 0x9F )
		children = lead & 15;
	else if ( lead >= 0xA0 && lead <= 0xBF ) {

		length = lead & 31;
		kind = 1;

	} else {

		switch ( lead ) {

			case 0xC0: value.add ( L"nil" ); break;
			case 0xC2: value.add ( L"false" ); break;
			case 0xC3: value.add ( L"true" ); break;

			case 0xC4: case 0xC5: case 0xC6: {

				int32_t width = 1 << ( lead - 0xC4 );

				if ( !need ( width ) )
					return false;

				length = static_cast < int32_t > ( big ( width ) );
				kind = 2;

				break;

			}

			case 0xC7: case 0xC8: case 0xC9: {

				int32_t width = 1 << ( lead - 0xC7 );

				if ( !need ( width + 1 ) )
					return false;

				length = static_cast < int32_t > ( big ( width ) );
				value.add ( L"ext " ).number ( static_cast < int8_t > ( data [ at++ ] ) ).add ( L": " );
				kind = 2;

				break;

			}

			case 0xCA: {

				if ( !need ( 4 ) )
					return false;

				uint32_t bits = static_cast < uint32_t > ( big ( 4 ) );
				float real = 0.0f;

				__builtin_memcpy ( &real, &bits, 4 );
				value.fixed ( real, 6 );

				break;

			}

			case 0xCB: {

				if ( !need ( 8 ) )
					return false;

				uint64_t bits = big ( 8 );
				double real = 0.0;

				__builtin_memcpy ( &real, &bits, 8 );
				value.fixed ( real, 6 );

				break;

			}

			case 0xCC: case 0xCD: case 0xCE: case 0xCF: {

				int32_t width = 1 << ( lead - 0xCC );

				if ( !need ( width ) )
					return false;

				value.grouped ( big ( width ) );

				break;

			}

			case 0xD0: case 0xD1: case 0xD2: case 0xD3: {

				int32_t width = 1 << ( lead - 0xD0 );

				if ( !need ( width ) )
					return false;

				uint64_t raw = big ( width );
				int32_t shift = 64 - width * 8;

				value.number ( static_cast < int64_t > ( raw << shift ) >> shift );

				break;

			}

			case 0xD4: case 0xD5: case 0xD6: case 0xD7: case 0xD8: {

				length = 1 << ( lead - 0xD4 );

				if ( !need ( 1 ) )
					return false;

				value.add ( L"ext " ).number ( static_cast < int8_t > ( data [ at++ ] ) ).add ( L": " );
				kind = 2;

				break;

			}

			case 0xD9: case 0xDA: case 0xDB: {

				int32_t width = 1 << ( lead - 0xD9 );

				if ( !need ( width ) )
					return false;

				length = static_cast < int32_t > ( big ( width ) );
				kind = 1;

				break;

			}

			case 0xDC: case 0xDD: {

				int32_t width = lead == 0xDC ? 2 : 4;

				if ( !need ( width ) )
					return false;

				children = static_cast < int32_t > ( big ( width ) );

				break;

			}

			case 0xDE: case 0xDF: {

				int32_t width = lead == 0xDE ? 2 : 4;

				if ( !need ( width ) )
					return false;

				children = static_cast < int32_t > ( big ( width ) );
				map = true;

				break;

			}

			default: return false;

		}

	}

	if ( length >= 0 ) {

		if ( length > size - at )
			return false;

		if ( kind == 1 ) {

			if ( !valid_utf8 ( data + at, length ) )
				return false;

			quote_bytes ( data + at, length, value );
			strings++;

		} else {

			value.number ( length ).add ( length == 1 ? L" byte: " : L" bytes: " );
			hex_bytes ( data + at, length, value );

		}

		at += length;

	}

	if ( children < 0 ) {

		add_node ( out, depth, label, value.text ( ), begin, at - begin );

		return true;

	}

	if ( children > size - at )
		return false;

	value.add ( map ? L"map, " : L"array, " ).number ( children ).add ( map ? ( children == 1 ? L" entry" : L" entries" ) : ( children == 1 ? L" item" : L" items" ) );

	int32_t slot = out.nodes.count ( );

	add_node ( out, depth, label, value.text ( ), begin, 0 );

	for ( int32_t i = 0; i < children; i++ ) {

		base::writer name;

		if ( map ) {

			if ( !msgpack_scalar_text ( data, size, at, name ) ) {

				name.clear ( );
				name.add ( L"key " ).number ( i );

			}

			decoded keys;

			if ( !msgpack_item ( data, size, at, depth + 1, L"key", keys, strings ) )
				return false;

		} else
			name.add ( L"[" ).number ( i ).add ( L"]" );

		if ( !msgpack_item ( data, size, at, depth + 1, name.text ( ), out, strings ) )
			return false;

	}

	out.nodes [ static_cast < size_t > ( slot ) ].length = at - begin;

	return true;

}

bool wire::decode_msgpack ( const uint8_t* data, int32_t size, decoded& out ) {

	int32_t at = 0;
	int32_t strings = 0;

	out.kind = format::MSGPACK;
	out.nodes.clear ( );

	if ( size < 2 )
		return false;

	uint8_t lead = data [ 0 ];
	bool container = ( lead >= 0x80 && lead <= 0x9F ) || ( lead >= 0xDC && lead <= 0xDF );

	if ( !container || !msgpack_item ( data, size, at, 0, L"root", out, strings ) || at != size )
		return false;

	bool map = ( lead >= 0x80 && lead <= 0x8F ) || lead == 0xDE || lead == 0xDF;

	out.score = ( map ? 30 : 20 ) + ( strings > 8 ? 16 : strings * 2 );

	return true;

}