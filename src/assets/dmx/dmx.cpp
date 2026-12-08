#include "assets/dmx/dmx.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const assets::dmx_kind_names [ dmx_kind_count ] = { L"", L"element", L"int", L"float", L"bool", L"string", L"binary", L"time", L"color", L"vector2", L"vector3", L"vector4", L"qangle", L"quaternion", L"matrix" };

const int32_t assets::dmx_kind_widths [ dmx_kind_count ] = { 0, 1, 1, 1, 1, 1, 1, 1, 4, 2, 3, 4, 3, 4, 16 };

assets::dmx_kind assets::dmx_kind_from_name ( const wchar_t* name, bool& array ) {

	array = false;

	if ( !name )
		return dmx_kind::NONE;

	wchar_t base_name [ 64 ] = { };
	int32_t length = base::text_length ( name );

	base::copy_text ( name, base_name, 64 );

	if ( length > 6 && base::same_text ( name + length - 6, L"_array" ) ) {

		array = true;
		base_name [ length - 6 ] = 0;

	}

	for ( int32_t k = 1; k < dmx_kind_count; k++ )
		if ( base::same_text ( base_name, dmx_kind_names [ k ] ) )
			return static_cast < dmx_kind > ( k );

	if ( base::same_text ( base_name, L"angle" ) )
		return dmx_kind::ANGLE;

	return dmx_kind::NONE;

}

const assets::dmx_attribute* assets::dmx_find ( const dmx_element& element, const wchar_t* name ) {

	for ( const dmx_attribute& attribute : element.attributes )
		if ( base::same_text ( attribute.name.get ( ), name ) )
			return &attribute;

	return nullptr;

}

int32_t assets::dmx_element_ref ( const dmx_document& doc, const dmx_element& element, const wchar_t* name ) {

	const dmx_attribute* attribute = dmx_find ( element, name );

	if ( !attribute || attribute->kind != dmx_kind::ELEMENT || attribute->elements.empty ( ) )
		return -1;

	int32_t index = attribute->elements [ 0 ];

	return index >= 0 && index < doc.elements.count ( ) ? index : -1;

}

const wchar_t* assets::dmx_string ( const dmx_element& element, const wchar_t* name ) {

	const dmx_attribute* attribute = dmx_find ( element, name );

	return attribute && !attribute->strings.empty ( ) ? attribute->strings [ 0 ].get ( ) : L"";

}

int32_t assets::dmx_add_element ( dmx_document& doc, const wchar_t* type, const wchar_t* name ) {

	dmx_element& made = doc.elements.emplace ( );
	base::writer id;
	int32_t index = doc.elements.count ( ) - 1;

	id.add ( L"504c554d-0000-4000-8000-" ).hex ( static_cast < uint64_t > ( index ) + 1, 12 );
	made.type = base::text ( type );
	made.name = base::text ( name ? name : L"" );
	made.id = base::text ( id.text ( ) );

	if ( doc.root < 0 )
		doc.root = index;

	return index;

}

assets::dmx_attribute& assets::dmx_add_attribute ( dmx_document& doc, int32_t element, const wchar_t* name, dmx_kind kind, bool array ) {

	dmx_attribute& made = doc.elements [ static_cast < size_t > ( element ) ].attributes.emplace ( );

	made.name = base::text ( name );
	made.kind = kind;
	made.array = array;

	return made;

}

bool assets::read_dmx_text ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem ) {

	out = dmx_document ( );

	base::list < dmx_token > tokens;
	uint64_t at = 0;

	while ( at < size ) {

		uint8_t c = data [ at ];

		if ( c == '<' && at + 3 < size && data [ at + 1 ] == '!' && data [ at + 2 ] == '-' && data [ at + 3 ] == '-' ) {

			uint64_t start = at;

			while ( at + 2 < size && !( data [ at ] == '-' && data [ at + 1 ] == '-' && data [ at + 2 ] == '>' ) )
				at++;

			base::writer header;

			for ( uint64_t k = start; k < at; k++ )
				header.add ( static_cast < wchar_t > ( data [ k ] ) );

			int32_t format_at = base::find_folded ( header.text ( ), L"format " );
			const wchar_t* format = format_at >= 0 ? header.text ( ) + format_at : nullptr;

			if ( format ) {

				wchar_t word [ 64 ] = { };
				int32_t n = 0;

				format += 7;

				while ( *format && *format != L' ' && n < 63 )
					word [ n++ ] = *format++;

				out.format = base::text ( word );

				double version = 0.0;

				while ( *format == L' ' )
					format++;

				for ( ; *format >= L'0' && *format <= L'9'; format++ )
					version = version * 10.0 + static_cast < double > ( *format - L'0' );

				out.format_version = static_cast < int32_t > ( version );

			}

			at += 3;

			continue;

		}

		if ( c == '/' && at + 1 < size && data [ at + 1 ] == '/' ) {

			while ( at < size && data [ at ] != '\n' )
				at++;

			continue;

		}

		if ( c == '"' ) {

			base::writer value;

			at++;

			while ( at < size && data [ at ] != '"' ) {

				if ( data [ at ] == '\\' && at + 1 < size ) {

					at++;
					value.add ( data [ at ] == 'n' ? L'\n' : data [ at ] == 't' ? L'\t' : static_cast < wchar_t > ( data [ at ] ) );

				} else
					value.add ( static_cast < wchar_t > ( data [ at ] ) );

				at++;

			}

			at++;

			dmx_token& token = tokens.emplace ( );

			token.kind = 1;
			token.text = base::text ( value.text ( ) );

			continue;

		}

		int32_t kind = c == '{' ? 2 : c == '}' ? 3 : c == '[' ? 4 : c == ']' ? 5 : c == ',' ? 6 : 0;

		if ( kind )
			tokens.emplace ( ).kind = kind;

		at++;

	}

	int32_t position = 0;

	auto peek = [ & ] ( int32_t offset ) {

		return position + offset < tokens.count ( ) ? tokens [ static_cast < size_t > ( position + offset ) ].kind : 0;

	};

	auto parse_numbers = [ ] ( const wchar_t* text, base::list < double >& into, dmx_kind kind ) {

		if ( kind == dmx_kind::BOOLEAN ) {

			into.push ( text && ( text [ 0 ] == L'1' || base::same_text ( text, L"true" ) ) ? 1.0 : 0.0 );

			return;

		}

		const wchar_t* at_text = text;

		while ( at_text && *at_text ) {

			while ( *at_text == L' ' || *at_text == L'\t' )
				at_text++;

			if ( !*at_text )
				break;

			wchar_t part [ 64 ] = { };
			int32_t n = 0;
			double value = 0.0;

			while ( *at_text && *at_text != L' ' && *at_text != L'\t' && n < 63 )
				part [ n++ ] = *at_text++;

			base::parse_real ( part, value );
			into.push ( value );

		}

	};

	int32_t depth_guard = 0;
	bool failed = false;

	auto parse_element = [ & ] ( auto& self, const wchar_t* type ) -> int32_t {

		if ( ++depth_guard > 4096 || peek ( 0 ) != 2 ) {

			failed = true;

			return -1;

		}

		position++;

		int32_t index = out.elements.count ( );

		out.elements.emplace ( ).type = base::text ( type );

		while ( !failed && position < tokens.count ( ) && peek ( 0 ) != 3 ) {

			if ( peek ( 0 ) != 1 || peek ( 1 ) != 1 ) {

				failed = true;

				break;

			}

			base::text name = tokens [ static_cast < size_t > ( position ) ].text;
			base::text type_name = tokens [ static_cast < size_t > ( position + 1 ) ].text;

			position += 2;

			if ( peek ( 0 ) == 2 ) {

				int32_t child = self ( self, type_name.get ( ) );
				dmx_attribute& attribute = out.elements [ static_cast < size_t > ( index ) ].attributes.emplace ( );

				attribute.name = name;
				attribute.kind = dmx_kind::ELEMENT;
				attribute.elements.push ( child );
				attribute.references.push ( base::text ( L"" ) );

				continue;

			}

			if ( base::same_text ( type_name.get ( ), L"elementid" ) ) {

				if ( peek ( 0 ) == 1 )
					out.elements [ static_cast < size_t > ( index ) ].id = tokens [ static_cast < size_t > ( position++ ) ].text;

				continue;

			}

			bool array = false;
			dmx_kind kind = dmx_kind_from_name ( type_name.get ( ), array );
			dmx_attribute attribute;

			attribute.name = name;
			attribute.kind = kind;
			attribute.array = array;

			if ( array ) {

				if ( peek ( 0 ) != 4 ) {

					failed = true;

					break;

				}

				position++;

				while ( !failed && position < tokens.count ( ) && peek ( 0 ) != 5 ) {

					if ( peek ( 0 ) == 6 ) {

						position++;

						continue;

					}

					if ( peek ( 0 ) != 1 ) {

						failed = true;

						break;

					}

					base::text value = tokens [ static_cast < size_t > ( position++ ) ].text;

					if ( kind == dmx_kind::ELEMENT ) {

						if ( peek ( 0 ) == 2 ) {

							attribute.elements.push ( self ( self, value.get ( ) ) );
							attribute.references.push ( base::text ( L"" ) );

						} else if ( peek ( 0 ) == 1 ) {

							attribute.elements.push ( -1 );
							attribute.references.push ( tokens [ static_cast < size_t > ( position++ ) ].text );

						}

					} else if ( kind == dmx_kind::STRING || kind == dmx_kind::BINARY )
						attribute.strings.push ( value );
					else
						parse_numbers ( value.get ( ), attribute.numbers, kind );

				}

				position++;

			} else {

				if ( peek ( 0 ) != 1 ) {

					failed = true;

					break;

				}

				base::text value = tokens [ static_cast < size_t > ( position++ ) ].text;

				if ( kind == dmx_kind::ELEMENT ) {

					attribute.elements.push ( -1 );
					attribute.references.push ( value );

				} else if ( kind == dmx_kind::STRING || kind == dmx_kind::BINARY )
					attribute.strings.push ( value );
				else
					parse_numbers ( value.get ( ), attribute.numbers, kind );

				if ( base::same_text ( name.get ( ), L"name" ) && kind == dmx_kind::STRING )
					out.elements [ static_cast < size_t > ( index ) ].name = value;

			}

			out.elements [ static_cast < size_t > ( index ) ].attributes.push ( static_cast < dmx_attribute&& > ( attribute ) );

		}

		position++;
		depth_guard--;

		return index;

	};

	while ( !failed && position + 1 < tokens.count ( ) ) {

		if ( peek ( 0 ) != 1 || peek ( 1 ) != 2 ) {

			failed = true;

			break;

		}

		base::text type = tokens [ static_cast < size_t > ( position++ ) ].text;
		int32_t index = parse_element ( parse_element, type.get ( ) );

		if ( out.root < 0 )
			out.root = index;

	}

	if ( failed || out.elements.empty ( ) ) {

		problem = base::text ( L"the keyvalues2 text does not parse" );

		return false;

	}

	for ( dmx_element& element : out.elements )
		for ( dmx_attribute& attribute : element.attributes )
			for ( int32_t k = 0; k < attribute.elements.count ( ) && k < attribute.references.count ( ); k++ ) {

				const wchar_t* id = attribute.references [ static_cast < size_t > ( k ) ].get ( );

				if ( attribute.elements [ static_cast < size_t > ( k ) ] >= 0 || !id || !id [ 0 ] )
					continue;

				for ( int32_t e = 0; e < out.elements.count ( ); e++ )
					if ( base::same_text ( out.elements [ static_cast < size_t > ( e ) ].id.get ( ), id ) )
						attribute.elements [ static_cast < size_t > ( k ) ] = e;

			}

	return true;

}

void assets::write_dmx_text ( const dmx_document& doc, base::list < char >& out ) {

	base::writer text;

	out.clear ( );

	auto flush = [ & ] ( ) {

		for ( const wchar_t* at = text.text ( ); *at; at++ )
			out.push ( static_cast < char > ( *at == 0x2212 ? L'-' : *at < 128 ? *at : L'?' ) );

		text.clear ( );

	};

	text.add ( L"<!-- dmx encoding keyvalues2 1 format " ).add ( doc.format.get ( ) && *doc.format.get ( ) ? doc.format.get ( ) : L"model" ).add ( L" " ).number ( doc.format_version ? doc.format_version : 1 ).add ( L" -->\n" );

	auto value_text = [ & ] ( const dmx_attribute& attribute, int32_t item ) {

		int32_t width = dmx_kind_widths [ static_cast < int32_t > ( attribute.kind ) ];

		for ( int32_t k = 0; k < width; k++ ) {

			double value = attribute.numbers [ static_cast < size_t > ( item * width + k ) ];

			if ( k )
				text.add ( L" " );

			if ( attribute.kind == dmx_kind::INTEGER || attribute.kind == dmx_kind::BOOLEAN || attribute.kind == dmx_kind::COLOR )
				text.number ( static_cast < int64_t > ( value ) );
			else
				text.fixed ( value, 6 );

		}

	};

	flush ( );

	for ( int32_t e = 0; e < doc.elements.count ( ); e++ ) {

		const dmx_element& element = doc.elements [ static_cast < size_t > ( e ) ];

		text.add ( L"\"" ).add ( element.type.get ( ) ).add ( L"\"\n{\n\t\"id\" \"elementid\" \"" ).add ( element.id.get ( ) ).add ( L"\"\n" );

		if ( !dmx_find ( element, L"name" ) ) {

			text.add ( L"\t\"name\" \"string\" \"" );

			for ( const wchar_t* at = element.name.get ( ); at && *at; at++ ) {

				if ( *at == L'"' || *at == L'\\' )
					text.add ( L"\\" );

				text.add ( *at );

			}

			text.add ( L"\"\n" );
			flush ( );

		}

		for ( const dmx_attribute& attribute : element.attributes ) {

			text.add ( L"\t\"" ).add ( attribute.name.get ( ) ).add ( L"\" \"" ).add ( dmx_kind_names [ static_cast < int32_t > ( attribute.kind ) ] ).add ( attribute.array ? L"_array\"" : L"\"" );

			int32_t width = dmx_kind_widths [ static_cast < int32_t > ( attribute.kind ) ];
			int32_t items = attribute.kind == dmx_kind::ELEMENT ? attribute.elements.count ( ) : attribute.kind == dmx_kind::STRING || attribute.kind == dmx_kind::BINARY ? attribute.strings.count ( ) : width ? attribute.numbers.count ( ) / width : 0;

			if ( attribute.array )
				text.add ( L"\n\t[\n" );

			for ( int32_t item = 0; item < items; item++ ) {

				text.add ( attribute.array ? L"\t\t" : L" " );

				if ( attribute.kind == dmx_kind::ELEMENT ) {

					int32_t target = attribute.elements [ static_cast < size_t > ( item ) ];

					if ( attribute.array )
						text.add ( L"\"element\" " );

					text.add ( L"\"" ).add ( target >= 0 && target < doc.elements.count ( ) ? doc.elements [ static_cast < size_t > ( target ) ].id.get ( ) : L"" ).add ( L"\"" );

				} else if ( attribute.kind == dmx_kind::STRING || attribute.kind == dmx_kind::BINARY ) {

					text.add ( L"\"" );

					for ( const wchar_t* at = attribute.strings [ static_cast < size_t > ( item ) ].get ( ); at && *at; at++ ) {

						if ( *at == L'"' || *at == L'\\' )
							text.add ( L"\\" );

						text.add ( *at );

						if ( text.size ( ) > 1800 )
							flush ( );

					}

					text.add ( L"\"" );

				} else {

					text.add ( L"\"" );
					value_text ( attribute, item );
					text.add ( L"\"" );

				}

				text.add ( attribute.array && item + 1 < items ? L",\n" : attribute.array ? L"\n" : L"" );
				flush ( );

			}

			if ( !attribute.array && !items )
				text.add ( L" \"\"" );

			text.add ( attribute.array ? L"\t]\n" : L"\n" );
			flush ( );

		}

		text.add ( L"}\n\n" );
		flush ( );

	}

}

bool assets::read_dmx ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem ) {

	const char* header = "<!-- dmx encoding ";
	uint64_t length = 18;
	bool tagged = size > length;

	for ( uint64_t k = 0; tagged && k < length; k++ )
		tagged = data [ k ] == static_cast < uint8_t > ( header [ k ] );

	if ( tagged && size > length + 6 && data [ length ] == 'b' && data [ length + 1 ] == 'i' && data [ length + 2 ] == 'n' )
		return read_dmx_binary ( data, size, out, problem );

	return read_dmx_text ( data, size, out, problem );

}

bool assets::read_dmx_binary ( const uint8_t* data, uint64_t size, dmx_document& out, base::text& problem ) {

	out = dmx_document ( );

	uint64_t at = 0;
	int32_t version = 0;
	base::writer header;

	while ( at < size && data [ at ] != '\n' && data [ at ] != 0 ) {

		header.add ( static_cast < wchar_t > ( data [ at ] ) );
		at++;

	}

	int32_t encoding_at = base::find_folded ( header.text ( ), L"binary " );
	const wchar_t* encoding = encoding_at >= 0 ? header.text ( ) + encoding_at : nullptr;
	int32_t format_at = base::find_folded ( header.text ( ), L"format " );
			const wchar_t* format = format_at >= 0 ? header.text ( ) + format_at : nullptr;
	double number = 0.0;

	if ( !encoding || encoding [ 7 ] < L'0' || encoding [ 7 ] > L'9' ) {

		problem = base::text ( L"not a binary DMX header" );

		return false;

	}

	for ( const wchar_t* digit = encoding + 7; *digit >= L'0' && *digit <= L'9'; digit++ )
		version = version * 10 + static_cast < int32_t > ( *digit - L'0' );

	if ( format ) {

		wchar_t word [ 64 ] = { };
		int32_t n = 0;
		const wchar_t* cursor = format + 7;

		while ( *cursor && *cursor != L' ' && n < 63 )
			word [ n++ ] = *cursor++;

		out.format = base::text ( word );

		while ( *cursor == L' ' )
			cursor++;

		for ( ; *cursor >= L'0' && *cursor <= L'9'; cursor++ )
			out.format_version = out.format_version * 10 + static_cast < int32_t > ( *cursor - L'0' );

	}

	while ( at < size && data [ at ] != 0 )
		at++;

	at++;

	bool bad = false;
	base::list < base::text > strings;

	auto need = [ & ] ( uint64_t count ) {

		if ( at + count > size )
			bad = true;

		return !bad;

	};

	auto u8 = [ & ] ( ) -> uint32_t {

		return need ( 1 ) ? data [ at++ ] : 0u;

	};

	auto i16 = [ & ] ( ) -> int32_t {

		if ( !need ( 2 ) )
			return 0;

		int32_t value = static_cast < int16_t > ( data [ at ] | data [ at + 1 ] << 8 );

		at += 2;

		return value;

	};

	auto i32 = [ & ] ( ) -> int32_t {

		if ( !need ( 4 ) )
			return 0;

		int32_t value = static_cast < int32_t > ( static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24 );

		at += 4;

		return value;

	};

	auto f32 = [ & ] ( ) -> double {

		uint32_t bits = static_cast < uint32_t > ( i32 ( ) );
		float value = 0.0f;

		for ( int32_t b = 0; b < 4; b++ )
			reinterpret_cast < uint8_t* > ( &value ) [ b ] = static_cast < uint8_t > ( bits >> ( b * 8 ) );

		return value;

	};

	auto raw_string = [ & ] ( ) {

		base::writer value;

		while ( at < size && data [ at ] != 0 )
			value.add ( static_cast < wchar_t > ( data [ at++ ] ) );

		if ( at >= size )
			bad = true;

		at++;

		return base::text ( value.text ( ) );

	};

	auto dict_string = [ & ] ( ) {

		if ( version < 2 )
			return raw_string ( );

		int32_t index = version >= 5 ? i32 ( ) : i16 ( );

		return index >= 0 && index < strings.count ( ) ? strings [ static_cast < size_t > ( index ) ] : base::text ( L"" );

	};

	if ( version >= 2 ) {

		int32_t count = version >= 4 ? i32 ( ) : i16 ( );

		for ( int32_t k = 0; k < count && !bad; k++ )
			strings.push ( raw_string ( ) );

	}

	int32_t element_count = i32 ( );

	if ( bad || element_count < 0 || element_count > 4000000 ) {

		problem = base::text ( L"the binary DMX element table is damaged" );

		return false;

	}

	for ( int32_t e = 0; e < element_count && !bad; e++ ) {

		dmx_element& element = out.elements.emplace ( );
		base::writer id;

		element.type = dict_string ( );
		element.name = version >= 4 ? dict_string ( ) : raw_string ( );

		for ( int32_t k = 0; k < 16 && need ( 1 ); k++ )
			id.hex ( data [ at++ ], 2 );

		element.id = base::text ( id.text ( ) );

	}

	for ( int32_t e = 0; e < element_count && !bad; e++ ) {

		int32_t attribute_count = i32 ( );

		for ( int32_t a = 0; a < attribute_count && !bad; a++ ) {

			dmx_attribute attribute;
			uint32_t type = 0;

			attribute.name = dict_string ( );
			type = u8 ( );
			attribute.array = type >= 15;
			attribute.kind = static_cast < dmx_kind > ( attribute.array ? type - 14 : type );

			if ( type == 0 || type > 28 ) {

				bad = true;

				break;

			}

			int32_t items = attribute.array ? i32 ( ) : 1;

			for ( int32_t item = 0; item < items && !bad; item++ ) {

				switch ( attribute.kind ) {

					case dmx_kind::ELEMENT: {

						int32_t index = i32 ( );

						if ( index == -2 ) {

							attribute.elements.push ( -1 );
							attribute.references.push ( raw_string ( ) );

						} else {

							attribute.elements.push ( index >= 0 && index < element_count ? index : -1 );
							attribute.references.push ( base::text ( L"" ) );

						}

						break;

					}

					case dmx_kind::INTEGER:
						attribute.numbers.push ( i32 ( ) );
						break;

					case dmx_kind::REAL:
						attribute.numbers.push ( f32 ( ) );
						break;

					case dmx_kind::BOOLEAN:
						attribute.numbers.push ( u8 ( ) ? 1.0 : 0.0 );
						break;

					case dmx_kind::STRING:
						attribute.strings.push ( version >= 4 && !attribute.array ? dict_string ( ) : raw_string ( ) );
						break;

					case dmx_kind::BINARY: {

						int32_t length = i32 ( );
						base::writer hex;

						for ( int32_t k = 0; k < length && need ( 1 ); k++ )
							hex.hex ( data [ at++ ], 2 );

						attribute.strings.push ( base::text ( hex.text ( ) ) );
						break;

					}

					case dmx_kind::TIME:
						attribute.numbers.push ( static_cast < double > ( i32 ( ) ) / 10000.0 );
						break;

					case dmx_kind::COLOR:
						for ( int32_t k = 0; k < 4; k++ )
							attribute.numbers.push ( u8 ( ) );
						break;

					default: {

						int32_t width = dmx_kind_widths [ static_cast < int32_t > ( attribute.kind ) ];

						for ( int32_t k = 0; k < width; k++ )
							attribute.numbers.push ( f32 ( ) );

						break;

					}

				}

			}

			if ( base::same_text ( attribute.name.get ( ), L"name" ) && attribute.kind == dmx_kind::STRING && !attribute.strings.empty ( ) )
				out.elements [ static_cast < size_t > ( e ) ].name = attribute.strings [ 0 ];

			out.elements [ static_cast < size_t > ( e ) ].attributes.push ( static_cast < dmx_attribute&& > ( attribute ) );

		}

	}

	if ( bad ) {

		problem = base::text ( L"the binary DMX ends early or has an unknown attribute type" );

		return false;

	}

	out.root = out.elements.empty ( ) ? -1 : 0;

	return true;

}

void assets::write_dmx_binary ( const dmx_document& doc, base::list < uint8_t >& out ) {

	out.clear ( );

	base::list < base::text > strings;
	base::writer header;

	header.add ( L"<!-- dmx encoding binary 5 format " ).add ( doc.format.get ( ) && *doc.format.get ( ) ? doc.format.get ( ) : L"model" ).add ( L" " ).number ( doc.format_version ? doc.format_version : 1 ).add ( L" -->\n" );

	for ( const wchar_t* at = header.text ( ); *at; at++ )
		out.push ( static_cast < uint8_t > ( *at ) );

	out.push ( 0 );

	auto index_of = [ & ] ( const wchar_t* text ) {

		for ( int32_t k = 0; k < strings.count ( ); k++ )
			if ( base::same_text ( strings [ static_cast < size_t > ( k ) ].get ( ), text ? text : L"" ) )
				return k;

		strings.push ( base::text ( text ? text : L"" ) );

		return strings.count ( ) - 1;

	};

	for ( const dmx_element& element : doc.elements ) {

		index_of ( element.type.get ( ) );
		index_of ( element.name.get ( ) );

		for ( const dmx_attribute& attribute : element.attributes ) {

			index_of ( attribute.name.get ( ) );

			if ( attribute.kind == dmx_kind::STRING && !attribute.array && !attribute.strings.empty ( ) )
				index_of ( attribute.strings [ 0 ].get ( ) );

		}

	}

	auto put32 = [ & ] ( int32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( value ) >> ( b * 8 ) ) );

	};

	auto put_float = [ & ] ( double value ) {

		float single = static_cast < float > ( value );

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( reinterpret_cast < const uint8_t* > ( &single ) [ b ] );

	};

	auto put_raw = [ & ] ( const wchar_t* text ) {

		for ( const wchar_t* at = text; at && *at; at++ )
			out.push ( static_cast < uint8_t > ( *at < 256 ? *at : L'?' ) );

		out.push ( 0 );

	};

	put32 ( strings.count ( ) );

	for ( const base::text& text : strings )
		put_raw ( text.get ( ) );

	put32 ( doc.elements.count ( ) );

	for ( int32_t e = 0; e < doc.elements.count ( ); e++ ) {

		const dmx_element& element = doc.elements [ static_cast < size_t > ( e ) ];

		put32 ( index_of ( element.type.get ( ) ) );
		put32 ( index_of ( element.name.get ( ) ) );

		for ( int32_t k = 0; k < 16; k++ )
			out.push ( static_cast < uint8_t > ( k == 15 ? e & 0xFF : k == 14 ? ( e >> 8 ) & 0xFF : k == 13 ? ( e >> 16 ) & 0xFF : k == 0 ? 0x50 : 0 ) );

	}

	for ( const dmx_element& element : doc.elements ) {

		put32 ( element.attributes.count ( ) );

		for ( const dmx_attribute& attribute : element.attributes ) {

			int32_t width = dmx_kind_widths [ static_cast < int32_t > ( attribute.kind ) ];
			int32_t items = attribute.kind == dmx_kind::ELEMENT ? attribute.elements.count ( ) : attribute.kind == dmx_kind::STRING || attribute.kind == dmx_kind::BINARY ? attribute.strings.count ( ) : width ? attribute.numbers.count ( ) / width : 0;

			put32 ( index_of ( attribute.name.get ( ) ) );
			out.push ( static_cast < uint8_t > ( static_cast < int32_t > ( attribute.kind ) + ( attribute.array ? 14 : 0 ) ) );

			if ( attribute.array )
				put32 ( items );

			for ( int32_t item = 0; item < ( attribute.array ? items : 1 ); item++ ) {

				switch ( attribute.kind ) {

					case dmx_kind::ELEMENT:
						put32 ( item < attribute.elements.count ( ) ? attribute.elements [ static_cast < size_t > ( item ) ] : -1 );
						break;

					case dmx_kind::INTEGER:
						put32 ( item < attribute.numbers.count ( ) ? static_cast < int32_t > ( attribute.numbers [ static_cast < size_t > ( item ) ] ) : 0 );
						break;

					case dmx_kind::BOOLEAN:
						out.push ( item < attribute.numbers.count ( ) && attribute.numbers [ static_cast < size_t > ( item ) ] != 0.0 ? 1 : 0 );
						break;

					case dmx_kind::STRING:
						if ( attribute.array )
							put_raw ( attribute.strings [ static_cast < size_t > ( item ) ].get ( ) );
						else
							put32 ( index_of ( attribute.strings.empty ( ) ? L"" : attribute.strings [ 0 ].get ( ) ) );
						break;

					case dmx_kind::TIME:
						put32 ( item < attribute.numbers.count ( ) ? static_cast < int32_t > ( attribute.numbers [ static_cast < size_t > ( item ) ] * 10000.0 + 0.5 ) : 0 );
						break;

					case dmx_kind::COLOR:
						for ( int32_t k = 0; k < 4; k++ )
							out.push ( static_cast < uint8_t > ( attribute.numbers [ static_cast < size_t > ( item * 4 + k ) ] ) );
						break;

					case dmx_kind::BINARY:
						put32 ( 0 );
						break;

					default:
						for ( int32_t k = 0; k < width; k++ )
							put_float ( attribute.numbers [ static_cast < size_t > ( item * width + k ) ] );
						break;

				}

			}

		}

	}

}