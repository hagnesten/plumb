#include "assets/kv3_text/kv3_text.h"
#include "assets/kv3_numbers/kv3_numbers.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

const wchar_t* const assets::kv3_flag_names [ kv3_flag_count ] = { L"", L"resource", L"resource_name", L"panorama", L"soundevent", L"subclass" };

void assets::kv3_text_item ( const kv3_tree& tree, int32_t item, int32_t depth, base::list < wchar_t >& out ) {

	const kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	auto put = [ & ] ( const wchar_t* text ) {

		for ( const wchar_t* at = text; at && *at; at++ )
			out.push ( *at );

	};

	auto indent = [ & ] ( int32_t level ) {

		for ( int32_t i = 0; i < level; i++ )
			out.push ( L'\t' );

	};

	auto scalar = [ & ] ( const kv3_item& value ) {

		base::writer text;

		if ( value.flag > 0 && value.flag < kv3_flag_count && value.kind == kv3_kind::STRING )
			text.add ( kv3_flag_names [ value.flag ] ).add ( L":" );

		switch ( value.kind ) {

			case kv3_kind::NONE:
				text.add ( L"null" );
				break;

			case kv3_kind::BOOLEAN:
				text.add ( value.integer ? L"true" : L"false" );
				break;

			case kv3_kind::INTEGER:

				if ( value.integer < 0 )
					text.add ( L"-" ).number ( -value.integer );
				else
					text.number ( value.integer );

				break;

			case kv3_kind::REAL:
				kv3_real_text ( value.real, value.type == kv3_type_float, text );
				break;

			case kv3_kind::STRING: {

				text.add ( L"\"" );

				for ( const wchar_t* at = value.text.get ( ); *at; at++ ) {

					if ( *at == L'"' )
						text.add ( L"\\\"" );
					else if ( *at == L'\\' )
						text.add ( L"\\\\" );
					else if ( *at == L'\n' )
						text.add ( L"\\n" );
					else if ( *at == L'\r' )
						text.add ( L"\\r" );
					else if ( *at == L'\t' )
						text.add ( L"\\t" );
					else
						text.add ( *at );

					if ( text.size ( ) > base::writer::capacity - 16 ) {

						put ( text.text ( ) );
						text.clear ( );

					}

				}

				text.add ( L"\"" );
				break;

			}

			case kv3_kind::BLOB: {

				text.add ( L"#[" );

				for ( int32_t i = 0; i < value.blob.count ( ); i++ ) {

					text.add ( L" " ).hex ( value.blob [ static_cast < size_t > ( i ) ], 2 );

					if ( text.size ( ) > base::writer::capacity - 16 ) {

						put ( text.text ( ) );
						text.clear ( );

					}

				}

				text.add ( L" ]" );
				break;

			}

			default:
				break;

		}

		put ( text.text ( ) );

	};

	auto simple = [ & ] ( const kv3_item& value ) {

		return value.kind != kv3_kind::OBJECT && value.kind != kv3_kind::ARRAY;

	};

	if ( node.kind == kv3_kind::OBJECT ) {

		put ( L"{\n" );

		for ( int32_t child : node.children ) {

			const kv3_item& member = tree.items [ static_cast < size_t > ( child ) ];
			bool plain_key = member.key.size ( ) > 0;

			for ( const wchar_t* at = member.key.get ( ); *at; at++ )
				plain_key = plain_key && ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' || *at == L'.' );

			indent ( depth + 1 );

			if ( plain_key )
				put ( member.key.get ( ) );
			else {

				put ( L"\"" );
				put ( member.key.get ( ) );
				put ( L"\"" );

			}

			put ( L" = " );

			if ( simple ( member ) )
				scalar ( member );
			else if ( member.kind == kv3_kind::ARRAY && member.children.empty ( ) )
				put ( L"[  ]" );
			else {

				bool inline_list = member.kind == kv3_kind::ARRAY && member.children.count ( ) <= 16;

				for ( int32_t element : member.children )
					inline_list = inline_list && simple ( tree.items [ static_cast < size_t > ( element ) ] ) && tree.items [ static_cast < size_t > ( element ) ].kind != kv3_kind::STRING && tree.items [ static_cast < size_t > ( element ) ].kind != kv3_kind::BLOB;

				if ( inline_list )
					kv3_text_item ( tree, child, depth + 1, out );
				else {

					out.push ( L'\n' );
					indent ( depth + 1 );
					kv3_text_item ( tree, child, depth + 1, out );

				}

			}

			out.push ( L'\n' );

		}

		indent ( depth );
		out.push ( L'}' );

		return;

	}

	if ( node.kind == kv3_kind::ARRAY ) {

		bool inline_list = node.children.count ( ) <= 16;

		for ( int32_t element : node.children )
			inline_list = inline_list && simple ( tree.items [ static_cast < size_t > ( element ) ] ) && tree.items [ static_cast < size_t > ( element ) ].kind != kv3_kind::STRING && tree.items [ static_cast < size_t > ( element ) ].kind != kv3_kind::BLOB;

		if ( inline_list ) {

			put ( L"[ " );

			for ( int32_t i = 0; i < node.children.count ( ); i++ ) {

				if ( i )
					put ( L", " );

				scalar ( tree.items [ static_cast < size_t > ( node.children [ static_cast < size_t > ( i ) ] ) ] );

			}

			put ( L" ]" );

			return;

		}

		put ( L"[\n" );

		for ( int32_t element : node.children ) {

			const kv3_item& value = tree.items [ static_cast < size_t > ( element ) ];

			indent ( depth + 1 );

			if ( simple ( value ) )
				scalar ( value );
			else
				kv3_text_item ( tree, element, depth + 1, out );

			put ( L",\n" );

		}

		indent ( depth );
		out.push ( L']' );

		return;

	}

	scalar ( node );

}

void assets::kv3_write_text ( const kv3_tree& tree, base::list < char >& out ) {

	out.clear ( );

	for ( const char* at = kv3_text_header; *at; at++ )
		out.push ( *at );

	out.push ( '\n' );

	if ( tree.root < 0 || tree.root >= tree.items.count ( ) )
		return;

	base::list < wchar_t > wide;

	kv3_text_item ( tree, tree.root, 0, wide );
	wide.push ( L'\n' );

	char bytes [ 8 ];

	for ( int32_t i = 0; i < wide.count ( ); i++ ) {

		int32_t length = base::utf8_from_wide ( &wide [ static_cast < size_t > ( i ) ], 1, bytes, 8 );

		for ( int32_t k = 0; k < length; k++ )
			out.push ( bytes [ k ] );

	}

}

void assets::kv3_text_skip ( kv3_text_reader& reader ) {

	while ( reader.at < reader.length ) {

		wchar_t c = reader.text [ reader.at ];

		if ( c == L'\n' ) {

			reader.line++;
			reader.at++;

		} else if ( c == L' ' || c == L'\t' || c == L'\r' || c == L',' )
			reader.at++;
		else if ( c == L'/' && reader.at + 1 < reader.length && reader.text [ reader.at + 1 ] == L'/' ) {

			while ( reader.at < reader.length && reader.text [ reader.at ] != L'\n' )
				reader.at++;

		} else if ( c == L'/' && reader.at + 1 < reader.length && reader.text [ reader.at + 1 ] == L'*' ) {

			reader.at += 2;

			while ( reader.at + 1 < reader.length && !( reader.text [ reader.at ] == L'*' && reader.text [ reader.at + 1 ] == L'/' ) ) {

				reader.line += reader.text [ reader.at ] == L'\n' ? 1 : 0;
				reader.at++;

			}

			reader.at += 2;

		} else if ( c == L'<' && reader.at + 3 < reader.length && reader.text [ reader.at + 1 ] == L'!' && reader.text [ reader.at + 2 ] == L'-' && reader.text [ reader.at + 3 ] == L'-' ) {

			reader.at += 4;

			while ( reader.at + 2 < reader.length && !( reader.text [ reader.at ] == L'-' && reader.text [ reader.at + 1 ] == L'-' && reader.text [ reader.at + 2 ] == L'>' ) ) {

				reader.line += reader.text [ reader.at ] == L'\n' ? 1 : 0;
				reader.at++;

			}

			reader.at += 3;

		} else
			break;

	}

}

bool assets::kv3_text_value ( kv3_text_reader& reader, kv3_tree& tree, int32_t parent, const wchar_t* key, int32_t depth ) {

	auto fail = [ & ] ( const wchar_t* what ) {

		if ( reader.problem.empty ( ) )
			reader.problem = base::text ( base::writer ( ).add ( what ).add ( L" on line " ).number ( reader.line ).text ( ) );

		return false;

	};

	auto make = [ & ] ( kv3_kind kind ) -> int32_t {

		if ( parent < 0 ) {

			kv3_item& made = tree.items.emplace ( );

			made.kind = kind;
			made.id = tree.next_id++;
			tree.root = tree.items.count ( ) - 1;

			return tree.root;

		}

		return tree_add ( tree, parent, -1, kind, key );

	};

	if ( depth > 64 )
		return fail ( L"Nested too deeply" );

	kv3_text_skip ( reader );

	if ( reader.at >= reader.length )
		return fail ( L"Missing value" );

	const wchar_t* text = reader.text;
	wchar_t c = text [ reader.at ];
	uint8_t flag = 0;

	if ( ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || c == L'_' ) {

		int32_t start = reader.at;

		while ( reader.at < reader.length && ( ( text [ reader.at ] >= L'a' && text [ reader.at ] <= L'z' ) || ( text [ reader.at ] >= L'A' && text [ reader.at ] <= L'Z' ) || ( text [ reader.at ] >= L'0' && text [ reader.at ] <= L'9' ) || text [ reader.at ] == L'_' ) )
			reader.at++;

		int32_t length = reader.at - start;

		auto word_is = [ & ] ( const wchar_t* word ) {

			return base::text_length ( word ) == length && base::starts_with ( text + start, length, word );

		};

		if ( reader.at < reader.length && text [ reader.at ] == L':' ) {

			for ( int32_t f = 1; f < kv3_flag_count; f++ )
				if ( word_is ( kv3_flag_names [ f ] ) )
					flag = static_cast < uint8_t > ( f );

			if ( !flag )
				return fail ( L"Unknown value flag" );

			reader.at++;
			c = reader.at < reader.length ? text [ reader.at ] : 0;

		} else if ( word_is ( L"true" ) || word_is ( L"false" ) ) {

			int32_t made = make ( kv3_kind::BOOLEAN );

			tree.items [ static_cast < size_t > ( made ) ].integer = word_is ( L"true" ) ? 1 : 0;

			return true;

		} else if ( word_is ( L"null" ) ) {

			make ( kv3_kind::NONE );

			return true;

		} else
			return fail ( L"Unexpected word" );

	}

	if ( c == L'{' ) {

		int32_t made = make ( kv3_kind::OBJECT );

		reader.at++;

		while ( true ) {

			kv3_text_skip ( reader );

			if ( reader.at >= reader.length )
				return fail ( L"Missing }" );

			if ( text [ reader.at ] == L'}' ) {

				reader.at++;

				return true;

			}

			base::writer member;

			if ( text [ reader.at ] == L'"' ) {

				reader.at++;

				while ( reader.at < reader.length && text [ reader.at ] != L'"' )
					member.add ( text [ reader.at++ ] );

				reader.at++;

			} else {

				while ( reader.at < reader.length && text [ reader.at ] != L' ' && text [ reader.at ] != L'\t' && text [ reader.at ] != L'=' && text [ reader.at ] != L'\r' && text [ reader.at ] != L'\n' )
					member.add ( text [ reader.at++ ] );

			}

			kv3_text_skip ( reader );

			if ( reader.at >= reader.length || text [ reader.at ] != L'=' )
				return fail ( L"Missing =" );

			reader.at++;

			if ( !kv3_text_value ( reader, tree, made, member.text ( ), depth + 1 ) )
				return false;

		}

	}

	if ( c == L'[' ) {

		int32_t made = make ( kv3_kind::ARRAY );

		reader.at++;

		while ( true ) {

			kv3_text_skip ( reader );

			if ( reader.at >= reader.length )
				return fail ( L"Missing ]" );

			if ( text [ reader.at ] == L']' ) {

				reader.at++;

				return true;

			}

			if ( !kv3_text_value ( reader, tree, made, nullptr, depth + 1 ) )
				return false;

		}

	}

	if ( c == L'#' && reader.at + 1 < reader.length && text [ reader.at + 1 ] == L'[' ) {

		int32_t made = make ( kv3_kind::BLOB );

		reader.at += 2;

		while ( true ) {

			kv3_text_skip ( reader );

			if ( reader.at >= reader.length )
				return fail ( L"Missing ] after binary data" );

			if ( text [ reader.at ] == L']' ) {

				reader.at++;

				return true;

			}

			int32_t value = 0;

			for ( int32_t k = 0; k < 2; k++ ) {

				wchar_t h = reader.at < reader.length ? text [ reader.at++ ] : 0;
				int32_t digit = h >= L'0' && h <= L'9' ? h - L'0' : ( h >= L'a' && h <= L'f' ? h - L'a' + 10 : ( h >= L'A' && h <= L'F' ? h - L'A' + 10 : -1 ) );

				if ( digit < 0 )
					return fail ( L"Bad binary data" );

				value = value * 16 + digit;

			}

			tree.items [ static_cast < size_t > ( made ) ].blob.push ( static_cast < uint8_t > ( value ) );

		}

	}

	if ( c == L'"' ) {

		int32_t made = make ( kv3_kind::STRING );
		base::list < wchar_t > value;
		bool triple = reader.at + 2 < reader.length && text [ reader.at + 1 ] == L'"' && text [ reader.at + 2 ] == L'"';

		reader.at += triple ? 3 : 1;

		if ( triple ) {

			if ( reader.at < reader.length && text [ reader.at ] == L'\r' )
				reader.at++;

			if ( reader.at < reader.length && text [ reader.at ] == L'\n' ) {

				reader.at++;
				reader.line++;

			}

			while ( reader.at + 2 < reader.length && !( text [ reader.at ] == L'"' && text [ reader.at + 1 ] == L'"' && text [ reader.at + 2 ] == L'"' ) ) {

				reader.line += text [ reader.at ] == L'\n' ? 1 : 0;
				value.push ( text [ reader.at++ ] );

			}

			if ( !value.empty ( ) && value [ static_cast < size_t > ( value.count ( ) - 1 ) ] == L'\n' )
				value.remove_at ( static_cast < size_t > ( value.count ( ) - 1 ) );

			reader.at += 3;

		} else {

			while ( reader.at < reader.length && text [ reader.at ] != L'"' ) {

				wchar_t ch = text [ reader.at++ ];

				if ( ch == L'\\' && reader.at < reader.length ) {

					wchar_t escaped = text [ reader.at++ ];

					ch = escaped == L'n' ? L'\n' : ( escaped == L'r' ? L'\r' : ( escaped == L't' ? L'\t' : escaped ) );

				}

				value.push ( ch );

			}

			if ( reader.at >= reader.length )
				return fail ( L"Missing closing quote" );

			reader.at++;

		}

		value.push ( 0 );
		tree.items [ static_cast < size_t > ( made ) ].text = base::text ( value.data ( ) );
		tree.items [ static_cast < size_t > ( made ) ].flag = flag;

		return true;

	}

	if ( flag )
		return fail ( L"A flag must be followed by a string" );

	if ( c == L'-' || c == L'+' || c == L'.' || ( c >= L'0' && c <= L'9' ) ) {

		int32_t start = reader.at;
		bool real = false;

		while ( reader.at < reader.length ) {

			wchar_t d = text [ reader.at ];

			if ( d == L'.' || d == L'e' || d == L'E' )
				real = true;
			else if ( !( ( d >= L'0' && d <= L'9' ) || d == L'-' || d == L'+' ) )
				break;

			reader.at++;

		}

		if ( real ) {

			double value = 0.0;

			if ( !kv3_parse_real ( text + start, reader.at - start, value ) )
				return fail ( L"Bad number" );

			tree.items [ static_cast < size_t > ( make ( kv3_kind::REAL ) ) ].real = value;

		} else {

			int64_t value = 0;
			bool negative = text [ start ] == L'-';
			int32_t at = start + ( text [ start ] == L'-' || text [ start ] == L'+' ? 1 : 0 );

			if ( at >= reader.at )
				return fail ( L"Bad number" );

			for ( ; at < reader.at; at++ )
				value = value * 10 + ( text [ at ] - L'0' );

			tree.items [ static_cast < size_t > ( make ( kv3_kind::INTEGER ) ) ].integer = negative ? -value : value;

		}

		return true;

	}

	return fail ( L"Unexpected character" );

}

bool assets::kv3_read_text ( const uint8_t* data, uint64_t size, kv3_tree& out, base::text& problem ) {

	out = kv3_tree ( );

	base::list < wchar_t > wide;

	wide.resize ( static_cast < size_t > ( size + 1 ) );

	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data ), static_cast < int32_t > ( size ), wide.data ( ), static_cast < int32_t > ( size + 1 ) );

	if ( made < 0 ) {

		problem = base::text ( L"The file is not valid UTF-8" );

		return false;

	}

	kv3_text_reader reader;

	reader.text = wide.data ( );
	reader.length = made;

	bool ok = kv3_text_value ( reader, out, -1, nullptr, 0 );

	if ( ok ) {

		kv3_text_skip ( reader );

		if ( reader.at < reader.length ) {

			ok = false;
			reader.problem = base::text ( base::writer ( ).add ( L"Extra text after the root on line " ).number ( reader.line ).text ( ) );

		}

	}

	problem = reader.problem;

	return ok && out.root >= 0;

}

void assets::kv3_short_value ( const kv3_tree& tree, int32_t item, base::writer& out ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return;

	const kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	if ( node.kind == kv3_kind::OBJECT ) {

		const wchar_t* name = tree_string ( tree, item, L"_class" );

		out.add ( *name ? name : L"{ }" );

	} else if ( node.kind == kv3_kind::ARRAY && node.children.count ( ) > 4 )
		out.add ( L"[ " ).number ( node.children.count ( ) ).add ( L" items ]" );
	else {

		base::list < wchar_t > text;

		kv3_text_item ( tree, item, 0, text );

		for ( int32_t i = 0; i < text.count ( ) && i < 60; i++ )
			out.add ( text [ static_cast < size_t > ( i ) ] == L'\n' || text [ static_cast < size_t > ( i ) ] == L'\t' ? L' ' : text [ static_cast < size_t > ( i ) ] );

		if ( text.count ( ) > 60 )
			out.add ( L"\x2026" );

	}

}

void assets::kv3_tree_diff ( const kv3_tree& before, int32_t left, const kv3_tree& after, int32_t right, const wchar_t* path, base::list < base::text >& out, int32_t limit ) {

	if ( out.count ( ) >= limit )
		return;

	auto line = [ & ] ( const wchar_t* verb, const wchar_t* where, int32_t old_item, int32_t new_item ) {

		base::writer text;

		text.add ( verb ).add ( L" " ).add ( where );

		if ( old_item >= 0 ) {

			text.add ( L": " );
			kv3_short_value ( before, old_item, text );

		}

		if ( new_item >= 0 ) {

			text.add ( old_item >= 0 ? L" \x2192 " : L": " );
			kv3_short_value ( after, new_item, text );

		}

		if ( out.count ( ) < limit )
			out.push ( base::text ( text.text ( ) ) );

	};

	const kv3_item& x = before.items [ static_cast < size_t > ( left ) ];
	const kv3_item& y = after.items [ static_cast < size_t > ( right ) ];
	base::writer ignored;

	if ( x.kind != y.kind || ( x.kind != kv3_kind::OBJECT && x.kind != kv3_kind::ARRAY ) ) {

		if ( !kv3_trees_equal ( before, left, after, right, false, ignored ) )
			line ( L"changed", path, left, right );

		return;

	}

	auto live = [ ] ( const kv3_tree& tree, const kv3_item& node, base::list < int32_t >& list ) {

		for ( int32_t child : node.children )
			if ( tree.items [ static_cast < size_t > ( child ) ].alive )
				list.push ( child );

	};

	base::list < int32_t > old_children;
	base::list < int32_t > new_children;

	live ( before, x, old_children );
	live ( after, y, new_children );

	if ( x.kind == kv3_kind::OBJECT ) {

		for ( int32_t child : old_children ) {

			const wchar_t* key = before.items [ static_cast < size_t > ( child ) ].key.get ( );
			int32_t match = tree_child ( after, right, key );
			base::writer where;

			where.add ( path ).add ( *path ? L"." : L"" ).add ( key );

			if ( match < 0 )
				line ( L"removed", where.text ( ), child, -1 );
			else
				kv3_tree_diff ( before, child, after, match, where.text ( ), out, limit );

		}

		for ( int32_t child : new_children ) {

			const wchar_t* key = after.items [ static_cast < size_t > ( child ) ].key.get ( );

			if ( tree_child ( before, left, key ) < 0 )
				line ( L"added", base::writer ( ).add ( path ).add ( *path ? L"." : L"" ).add ( key ).text ( ), -1, child );

		}

		return;

	}

	int32_t shared = old_children.count ( ) < new_children.count ( ) ? old_children.count ( ) : new_children.count ( );

	for ( int32_t i = 0; i < shared; i++ )
		kv3_tree_diff ( before, old_children [ static_cast < size_t > ( i ) ], after, new_children [ static_cast < size_t > ( i ) ], base::writer ( ).add ( path ).add ( L"[" ).number ( i ).add ( L"]" ).text ( ), out, limit );

	for ( int32_t i = shared; i < old_children.count ( ); i++ )
		line ( L"removed", base::writer ( ).add ( path ).add ( L"[" ).number ( i ).add ( L"]" ).text ( ), old_children [ static_cast < size_t > ( i ) ], -1 );

	for ( int32_t i = shared; i < new_children.count ( ); i++ )
		line ( L"added", base::writer ( ).add ( path ).add ( L"[" ).number ( i ).add ( L"]" ).text ( ), -1, new_children [ static_cast < size_t > ( i ) ] );

}

bool assets::kv3_trees_equal ( const kv3_tree& a, int32_t left, const kv3_tree& b, int32_t right, bool types, base::writer& where ) {

	const kv3_item& x = a.items [ static_cast < size_t > ( left ) ];
	const kv3_item& y = b.items [ static_cast < size_t > ( right ) ];

	auto differ = [ & ] ( const wchar_t* what ) {

		if ( !where.size ( ) ) {

			where.add ( what ).add ( L" at " ).add ( x.keyed ? x.key.get ( ) : L"[item]" ).add ( L" types " ).number ( x.type ).add ( L"/" ).number ( y.type ).add ( L" elements " ).number ( x.element ).add ( L"/" ).number ( y.element ).add ( L" values " ).number ( x.integer ).add ( L"/" ).number ( y.integer ).add ( L" " );
			kv3_real_text ( x.real, false, where );
			where.add ( L"/" );
			kv3_real_text ( y.real, false, where );

		}

		return false;

	};

	if ( x.kind != y.kind )
		return differ ( L"kind" );

	if ( x.keyed != y.keyed || ( x.keyed && !base::same_text ( x.key.get ( ), y.key.get ( ) ) ) )
		return differ ( L"key" );

	if ( x.flag != y.flag )
		return differ ( L"flag" );

	uint8_t left_type = x.type == kv3_type_side_array ? kv3_type_byte_array : x.type;
	uint8_t right_type = y.type == kv3_type_side_array ? kv3_type_byte_array : y.type;

	if ( types && ( left_type != right_type || x.element != y.element ) )
		return differ ( L"type" );

	switch ( x.kind ) {

		case kv3_kind::BOOLEAN:
		case kv3_kind::INTEGER:

			if ( x.integer != y.integer )
				return differ ( L"integer" );

			break;

		case kv3_kind::REAL:

			if ( x.real != y.real )
				return differ ( L"real" );

			break;

		case kv3_kind::STRING:

			if ( !base::same_text ( x.text.get ( ), y.text.get ( ) ) )
				return differ ( L"string" );

			break;

		case kv3_kind::BLOB:

			if ( x.blob.count ( ) != y.blob.count ( ) )
				return differ ( L"blob size" );

			for ( int32_t i = 0; i < x.blob.count ( ); i++ )
				if ( x.blob [ static_cast < size_t > ( i ) ] != y.blob [ static_cast < size_t > ( i ) ] )
					return differ ( L"blob" );

			break;

		default:
			break;

	}

	base::list < int32_t > left_children;
	base::list < int32_t > right_children;

	for ( int32_t child : x.children )
		if ( a.items [ static_cast < size_t > ( child ) ].alive )
			left_children.push ( child );

	for ( int32_t child : y.children )
		if ( b.items [ static_cast < size_t > ( child ) ].alive )
			right_children.push ( child );

	if ( left_children.count ( ) != right_children.count ( ) )
		return differ ( L"child count" );

	for ( int32_t i = 0; i < left_children.count ( ); i++ )
		if ( !kv3_trees_equal ( a, left_children [ static_cast < size_t > ( i ) ], b, right_children [ static_cast < size_t > ( i ) ], types, where ) )
			return false;

	return true;

}