#include "loader/script/pyc/pyc.h"
#include "bytecode/python/python.h"
#include "base/utf8/utf8.h"

uint8_t loader::marshal_reader::u8 ( ) {

	if ( at >= size ) {

		broken = true;

		return 0;

	}

	return data [ at++ ];

}

uint32_t loader::marshal_reader::u32 ( ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( u8 ( ) ) << ( i * 8 );

	return value;

}

void loader::marshal_quote ( const uint8_t* bytes, uint64_t length, bool binary, base::writer& out ) {

	out.add ( binary ? L"b'" : L"'" );

	uint64_t shown = length > 120 ? 120 : length;

	if ( binary ) {

		for ( uint64_t i = 0; i < shown; i++ ) {

			uint8_t c = bytes [ i ];

			if ( c == '\'' || c == '\\' )
				out.add ( L'\\' ).add ( static_cast < wchar_t > ( c ) );
			else if ( c >= 0x20 && c < 0x7F )
				out.add ( static_cast < wchar_t > ( c ) );
			else
				out.add ( L"\\x" ).hex ( c, 2 );

		}

	} else {

		wchar_t text [ 512 ];
		int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( bytes ), static_cast < int32_t > ( shown ), text, 511 );

		for ( int32_t i = 0; i < made; i++ ) {

			if ( text [ i ] == L'\'' || text [ i ] == L'\\' )
				out.add ( L'\\' ).add ( text [ i ] );
			else if ( text [ i ] == L'\n' )
				out.add ( L"\\n" );
			else if ( text [ i ] < 0x20 )
				out.add ( L"\\x" ).hex ( static_cast < uint64_t > ( text [ i ] ), 2 );
			else
				out.add ( text [ i ] );

		}

	}

	out.add ( length > shown ? L"...'" : L"'" );

}

bool loader::marshal_reader::code ( marshal_value& out ) {

	uint32_t count = minor <= 10 ? 6 : 5;

	for ( uint32_t i = 0; i < count; i++ )
		u32 ( );

	marshal_value bytes;
	marshal_value constants;
	marshal_value names;
	marshal_value locals;
	marshal_value frees;
	marshal_value cells;
	marshal_value skip;
	marshal_value name;
	marshal_value qualified;

	if ( !value ( bytes ) || !value ( constants ) || !value ( names ) || !value ( locals ) )
		return false;

	if ( minor <= 10 ) {

		if ( !value ( frees ) || !value ( cells ) || !value ( skip ) || !value ( name ) )
			return false;

		u32 ( );

		if ( !value ( skip ) )
			return false;

	} else {

		if ( !value ( skip ) || !value ( skip ) || !value ( name ) || !value ( qualified ) )
			return false;

		u32 ( );

		if ( !value ( skip ) || !value ( skip ) )
			return false;

	}

	if ( broken )
		return false;

	script_function& made = image->functions.emplace ( );
	const base::text& title = !qualified.raw.empty ( ) ? qualified.raw : name.raw;

	made.address = bytes.offset;
	made.size = bytes.length;
	made.name = title;
	made.constants = constants.items;
	made.names = names.raw_items;
	made.locals = locals.raw_items;

	for ( const base::text& item : cells.raw_items )
		made.cells.push ( item );

	for ( const base::text& item : frees.raw_items )
		made.cells.push ( item );

	out.type = 'c';
	out.raw = title;
	out.text.set ( base::writer ( ).add ( L"<code object " ).add ( title.get ( ) ).add ( L">" ).text ( ) );

	return true;

}

bool loader::marshal_reader::value ( marshal_value& out ) {

	out = marshal_value ( );

	if ( ++depth > 200 || broken ) {

		depth--;
		broken = true;

		return false;

	}

	uint8_t byte = u8 ( );
	uint8_t type = byte & 0x7F;
	int32_t slot = -1;
	base::writer text;
	bool good = true;

	if ( byte & 0x80 ) {

		slot = refs.count ( );
		refs.emplace ( );

	}

	out.type = type;

	switch ( type ) {

		case '0': text.add ( L"NULL" ); break;
		case 'N': text.add ( L"None" ); break;
		case 'T': text.add ( L"True" ); break;
		case 'F': text.add ( L"False" ); break;
		case '.': text.add ( L"Ellipsis" ); break;
		case 'S': text.add ( L"StopIteration" ); break;
		case 'i': text.number ( static_cast < int32_t > ( u32 ( ) ) ); break;

		case 'l': {

			int32_t digits = static_cast < int32_t > ( u32 ( ) );
			int32_t count = digits < 0 ? -digits : digits;
			uint64_t number = 0;

			for ( int32_t i = 0; i < count; i++ ) {

				uint32_t digit = u8 ( );

				digit |= static_cast < uint32_t > ( u8 ( ) ) << 8;

				if ( i < 4 )
					number |= static_cast < uint64_t > ( digit ) << ( 15 * i );

			}

			if ( count > 4 )
				text.add ( L"<long>" );
			else
				text.add ( digits < 0 ? L"-" : L"" ).grouped ( number );

			break;

		}

		case 'g': {

			uint64_t bits = 0;

			for ( int32_t i = 0; i < 8; i++ )
				bits |= static_cast < uint64_t > ( u8 ( ) ) << ( i * 8 );

			double number = 0;

			__builtin_memcpy ( &number, &bits, 8 );
			text.fixed ( number, 6 );
			break;

		}

		case 'f': {

			uint8_t length = u8 ( );

			for ( uint8_t i = 0; i < length; i++ )
				text.add ( static_cast < wchar_t > ( u8 ( ) ) );

			break;

		}

		case 'y':
			at += 16;
			text.add ( L"<complex>" );
			break;

		case 'x': {

			for ( int32_t k = 0; k < 2; k++ )
				at += u8 ( );

			text.add ( L"<complex>" );
			break;

		}

		case 's':
		case 't':
		case 'u':
		case 'a':
		case 'A':
		case 'z':
		case 'Z': {

			uint64_t length = type == 'z' || type == 'Z' ? u8 ( ) : u32 ( );

			if ( at + length > size ) {

				good = false;

				break;

			}

			out.offset = at;
			out.length = length;
			marshal_quote ( data + at, length, type == 's', text );

			if ( type != 's' ) {

				wchar_t raw [ 512 ];
				int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data + at ), static_cast < int32_t > ( length > 1000 ? 1000 : length ), raw, 511 );

				raw [ made > 0 ? made : 0 ] = 0;
				out.raw.set ( raw );

			}

			at += length;
			break;

		}

		case '(':
		case ')':
		case '[':
		case '<':
		case '>': {

			uint32_t count = type == ')' ? u8 ( ) : u32 ( );

			if ( count > 1000000 ) {

				good = false;

				break;

			}

			text.add ( type == '[' ? L"[" : ( type == '<' ? L"{" : ( type == '>' ? L"frozenset({" : L"(" ) ) );

			for ( uint32_t i = 0; i < count && good; i++ ) {

				marshal_value item;

				good = value ( item );

				if ( i < 8 )
					text.add ( i ? L", " : L"" ).add ( item.text.get ( ) );

				out.items.push ( item.text );
				out.raw_items.push ( item.raw.empty ( ) ? item.text : item.raw );

			}

			if ( count > 8 )
				text.add ( L", ..." );

			text.add ( type == '[' ? L"]" : ( type == '<' ? L"}" : ( type == '>' ? L"})" : ( count == 1 ? L",)" : L")" ) ) ) );
			break;

		}

		case ':': {

			text.add ( L"slice(" );

			for ( int32_t i = 0; i < 3 && good; i++ ) {

				marshal_value item;

				good = value ( item );
				text.add ( i ? L", " : L"" ).add ( item.text.get ( ) );

			}

			text.add ( L")" );
			break;

		}

		case '{': {

			text.add ( L"{" );

			for ( int32_t i = 0; good; i++ ) {

				if ( at < size && data [ at ] == '0' ) {

					at++;

					break;

				}

				marshal_value key;
				marshal_value item;

				good = value ( key ) && value ( item );

				if ( i < 8 )
					text.add ( i ? L", " : L"" ).add ( key.text.get ( ) ).add ( L": " ).add ( item.text.get ( ) );

			}

			text.add ( L"}" );
			break;

		}

		case 'c':
			good = code ( out );

			if ( good ) {

				depth--;

				if ( slot >= 0 )
					refs [ static_cast < size_t > ( slot ) ] = out;

				return true;

			}

			break;

		case 'r': {

			uint32_t index = u32 ( );

			if ( index >= static_cast < uint32_t > ( refs.count ( ) ) ) {

				good = false;

				break;

			}

			out = refs [ index ];
			depth--;

			return !broken;

		}

		default:
			good = false;
			break;

	}

	depth--;

	if ( !good || broken ) {

		broken = true;

		return false;

	}

	out.text.set ( text.text ( ) );

	if ( slot >= 0 )
		refs [ static_cast < size_t > ( slot ) ] = out;

	return true;

}

bool loader::pyc_read ( const uint8_t* data, uint64_t size, script_image& out ) {

	if ( size < 20 || data [ 2 ] != '\r' || data [ 3 ] != '\n' )
		return false;

	uint32_t magic = data [ 0 ] | static_cast < uint32_t > ( data [ 1 ] ) << 8;
	int32_t minor = bytecode::python_minor ( magic );

	if ( !minor )
		return false;

	marshal_reader reader;
	marshal_value root;

	out = script_image ( );
	out.kind = script_kind::python;
	out.minor = minor;
	out.magic = magic;
	reader.data = data;
	reader.size = size;
	reader.at = 16;
	reader.minor = minor;
	reader.image = &out;

	if ( !reader.value ( root ) || root.type != 'c' || out.functions.empty ( ) )
		return false;

	int32_t top = out.functions.count ( ) - 1;

	for ( int32_t i = 0; i < out.functions.count ( ); i++ )
		out.functions [ static_cast < size_t > ( i ) ].parent = i == top ? -1 : top;

	return true;

}

bool loader::pyc_parse ( binary& file ) {

	if ( file.size < 20 || file.data [ 2 ] != '\r' || file.data [ 3 ] != '\n' )
		return false;

	script_image* image = new script_image ( );

	if ( !pyc_read ( file.data, file.size, *image ) ) {

		delete image;

		return false;

	}

	script_release ( file );
	file.script = image;
	file.type = format::PYTHON_CODE;
	file.arch = machine::PYTHON;
	file.imports.clear ( );
	file.exports.clear ( );
	file.modules.clear ( );
	script_layout ( file, 16 );

	file.notes.push ( base::text ( base::writer ( ).add ( L"Python 3." ).number ( image->minor ).add ( L" bytecode (magic " ).number ( image->magic ).add ( L") with " ).number ( image->functions.count ( ) ).add ( image->functions.count ( ) == 1 ? L" code object." : L" code objects." ).text ( ) ) );

	return true;

}