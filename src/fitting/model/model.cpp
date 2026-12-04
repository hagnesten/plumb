#include "fitting/model/model.h"
#include "base/strings/strings.h"

const wchar_t* const fitting::kind_names [ kind_count ] = { L"Hex8", L"Hex16", L"Hex32", L"Hex64", L"Int8", L"Int16", L"Int32", L"Int64", L"UInt8", L"UInt16", L"UInt32", L"UInt64", L"Bool", L"Float", L"Double", L"Vector2", L"Vector3", L"Vector4", L"Matrix3x3", L"Matrix4x4", L"Text", L"UTF-16", L"char*", L"wchar_t*", L"Pointer", L"Class", L"Array", L"VTable", L"Function" };

const wchar_t* const fitting::kind_keys [ kind_count ] = { L"hex8", L"hex16", L"hex32", L"hex64", L"i8", L"i16", L"i32", L"i64", L"u8", L"u16", L"u32", L"u64", L"bool", L"float", L"double", L"vec2", L"vec3", L"vec4", L"mat3", L"mat4", L"text", L"wtext", L"textptr", L"wtextptr", L"ptr", L"class", L"array", L"vtable", L"func" };

bool fitting::is_hex ( kind type ) {

	return type == kind::HEX8 || type == kind::HEX16 || type == kind::HEX32 || type == kind::HEX64;

}

bool fitting::is_pointer ( kind type ) {

	return type == kind::TEXT_POINTER || type == kind::WTEXT_POINTER || type == kind::POINTER || type == kind::VTABLE || type == kind::FUNCTION;

}

bool fitting::needs_class ( kind type ) {

	return type == kind::INSTANCE || type == kind::POINTER;

}

int32_t fitting::fixed_size ( kind type, int32_t pointer_size ) {

	switch ( type ) {

		case kind::HEX8:
		case kind::INT8:
		case kind::UINT8:
		case kind::BOOL:
			return 1;

		case kind::HEX16:
		case kind::INT16:
		case kind::UINT16:
			return 2;

		case kind::HEX32:
		case kind::INT32:
		case kind::UINT32:
		case kind::FLOAT:
			return 4;

		case kind::HEX64:
		case kind::INT64:
		case kind::UINT64:
		case kind::DOUBLE:
		case kind::VEC2:
			return 8;

		case kind::VEC3: return 12;
		case kind::VEC4: return 16;
		case kind::MAT3: return 36;
		case kind::MAT4: return 64;

		case kind::TEXT_POINTER:
		case kind::WTEXT_POINTER:
		case kind::POINTER:
		case kind::VTABLE:
		case kind::FUNCTION:
			return pointer_size;

		default:
			return 0;

	}

}

int32_t fitting::node_size ( const model& m, const node& item, int32_t pointer_size, int32_t depth ) {

	switch ( item.type ) {

		case kind::TEXT:
			return item.length > 0 ? item.length : 1;

		case kind::WTEXT:
			return ( item.length > 0 ? item.length : 1 ) * 2;

		case kind::INSTANCE:
			return class_size ( m, item.target, pointer_size, depth + 1 );

		case kind::ARRAY: {

			int32_t count = item.length > 0 ? item.length : 1;
			int32_t each = item.element == kind::INSTANCE ? class_size ( m, item.target, pointer_size, depth + 1 ) : fixed_size ( item.element, pointer_size );

			return count * each;

		}

		default:
			return fixed_size ( item.type, pointer_size );

	}

}

int32_t fitting::class_size ( const model& m, int32_t index, int32_t pointer_size, int32_t depth ) {

	if ( index < 0 || index >= m.classes.count ( ) || depth > 16 )
		return 0;

	int32_t total = 0;

	for ( const node& item : m.classes [ static_cast < size_t > ( index ) ].nodes )
		total += node_size ( m, item, pointer_size, depth );

	return total;

}

int32_t fitting::node_offset ( const model& m, int32_t index, int32_t at, int32_t pointer_size ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return 0;

	const klass& owner = m.classes [ static_cast < size_t > ( index ) ];
	int32_t offset = 0;

	for ( int32_t i = 0; i < at && i < owner.nodes.count ( ); i++ )
		offset += node_size ( m, owner.nodes [ static_cast < size_t > ( i ) ], pointer_size );

	return offset;

}

int32_t fitting::node_at_offset ( const model& m, int32_t index, int32_t offset, int32_t pointer_size ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return -1;

	const klass& owner = m.classes [ static_cast < size_t > ( index ) ];
	int32_t at = 0;

	for ( int32_t i = 0; i < owner.nodes.count ( ); i++ ) {

		int32_t size = node_size ( m, owner.nodes [ static_cast < size_t > ( i ) ], pointer_size );

		if ( offset >= at && offset < at + size )
			return i;

		at += size;

	}

	return -1;

}

fitting::kind fitting::kind_from_key ( const wchar_t* key ) {

	for ( int32_t i = 0; i < kind_count; i++ ) {

		if ( base::same_text ( key, kind_keys [ i ] ) )
			return static_cast < kind > ( i );

	}

	return kind::HEX64;

}

fitting::kind fitting::hex_of_size ( int32_t size ) {

	return size >= 8 ? kind::HEX64 : ( size >= 4 ? kind::HEX32 : ( size >= 2 ? kind::HEX16 : kind::HEX8 ) );

}

void fitting::fill_hex ( base::list < node >& nodes, int32_t at, int32_t bytes ) {

	int32_t place = at < 0 ? 0 : ( at > nodes.count ( ) ? nodes.count ( ) : at );

	while ( bytes > 0 ) {

		node item;
		int32_t take = bytes >= 8 ? 8 : ( bytes >= 4 ? 4 : ( bytes >= 2 ? 2 : 1 ) );

		item.type = hex_of_size ( take );
		nodes.insert ( static_cast < size_t > ( place++ ), item );
		bytes -= take;

	}

}

int32_t fitting::add_class ( model& m, const wchar_t* name, const wchar_t* address, int32_t bytes ) {

	base::writer label;

	if ( name && *name )
		label.add ( name );
	else
		unique_name ( m, L"Class", label );

	klass& made = m.classes.emplace ( );

	made.name.set ( label.text ( ) );
	made.address.set ( address ? address : L"" );
	fill_hex ( made.nodes, 0, bytes );

	return m.classes.count ( ) - 1;

}

bool fitting::remove_class ( model& m, int32_t index ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return false;

	m.classes.remove_at ( static_cast < size_t > ( index ) );

	for ( klass& owner : m.classes ) {

		for ( node& item : owner.nodes ) {

			if ( item.target == index ) {

				item.target = -1;

				if ( item.type == kind::INSTANCE )
					item.type = kind::HEX64;

				if ( item.type == kind::ARRAY && item.element == kind::INSTANCE )
					item.element = kind::HEX8;

			} else if ( item.target > index )
				item.target--;

		}

	}

	return true;

}

void fitting::add_bytes ( model& m, int32_t index, int32_t at, int32_t bytes ) {

	if ( index < 0 || index >= m.classes.count ( ) || bytes <= 0 )
		return;

	klass& owner = m.classes [ static_cast < size_t > ( index ) ];

	fill_hex ( owner.nodes, at < 0 ? owner.nodes.count ( ) : at, bytes );

}

void fitting::remove_nodes ( model& m, int32_t index, int32_t first, int32_t count ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return;

	base::list < node >& nodes = m.classes [ static_cast < size_t > ( index ) ].nodes;

	if ( first < 0 || first >= nodes.count ( ) || count <= 0 )
		return;

	if ( first + count > nodes.count ( ) )
		count = nodes.count ( ) - first;

	nodes.remove_range ( static_cast < size_t > ( first ), static_cast < size_t > ( count ) );

}

bool fitting::retype ( model& m, int32_t index, int32_t at, kind type, int32_t pointer_size ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return false;

	if ( at < 0 || at >= m.classes [ static_cast < size_t > ( index ) ].nodes.count ( ) )
		return false;

	int32_t old_size = node_size ( m, m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( at ) ], pointer_size );
	node fresh = m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( at ) ];

	if ( fresh.type == type )
		return true;

	fresh.type = type;
	fresh.open = false;

	if ( type == kind::TEXT )
		fresh.length = old_size > 8 ? old_size : 8;
	else if ( type == kind::WTEXT )
		fresh.length = old_size > 8 ? old_size / 2 : 4;
	else if ( type == kind::ARRAY ) {

		fresh.element = kind::INT32;
		fresh.length = old_size >= 8 ? old_size / 4 : 2;
		fresh.target = -1;

	} else if ( type == kind::VTABLE )
		fresh.length = 8;
	else if ( type == kind::INSTANCE && ( fresh.target < 0 || fresh.target == index ) ) {

		base::writer label;

		unique_name ( m, L"Class", label );
		fresh.target = add_class ( m, label.text ( ), L"", old_size > 8 ? old_size : 16 );

	} else if ( type == kind::POINTER && fresh.target == index )
		fresh.target = -1;

	if ( !needs_class ( type ) && type != kind::ARRAY )
		fresh.target = -1;

	base::list < node >& nodes = m.classes [ static_cast < size_t > ( index ) ].nodes;
	int32_t new_size = node_size ( m, fresh, pointer_size );

	nodes [ static_cast < size_t > ( at ) ] = fresh;

	if ( new_size < old_size ) {

		fill_hex ( nodes, at + 1, old_size - new_size );

		return true;

	}

	int32_t wanted = new_size - old_size;

	while ( wanted > 0 && at + 1 < nodes.count ( ) ) {

		int32_t size = node_size ( m, nodes [ static_cast < size_t > ( at + 1 ) ], pointer_size );

		nodes.remove_at ( static_cast < size_t > ( at + 1 ) );

		if ( size > wanted ) {

			fill_hex ( nodes, at + 1, size - wanted );
			wanted = 0;

		} else
			wanted -= size;

	}

	return true;

}

bool fitting::move_node ( model& m, int32_t index, int32_t from, int32_t to ) {

	if ( index < 0 || index >= m.classes.count ( ) )
		return false;

	base::list < node >& nodes = m.classes [ static_cast < size_t > ( index ) ].nodes;

	if ( from < 0 || from >= nodes.count ( ) || to < 0 || to >= nodes.count ( ) || from == to )
		return false;

	node held = nodes [ static_cast < size_t > ( from ) ];

	nodes.remove_at ( static_cast < size_t > ( from ) );
	nodes.insert ( static_cast < size_t > ( to ), held );

	return true;

}

int32_t fitting::find_class ( const model& m, const wchar_t* name ) {

	for ( int32_t i = 0; i < m.classes.count ( ); i++ ) {

		if ( base::same_text ( m.classes [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	}

	return -1;

}

void fitting::unique_name ( const model& m, const wchar_t* stem, base::writer& out ) {

	for ( int32_t n = m.classes.count ( ) + 1; ; n++ ) {

		base::writer label;

		label.add ( stem ).number ( n );

		if ( find_class ( m, label.text ( ) ) < 0 ) {

			out.add ( label.text ( ) );

			return;

		}

	}

}

void fitting::field_name ( const node& item, int32_t offset, base::writer& out ) {

	if ( !item.name.empty ( ) ) {

		out.add ( item.name.get ( ) );

		return;

	}

	out.add ( is_hex ( item.type ) ? L"pad_" : L"field_" ).hex ( static_cast < uint64_t > ( offset ), 4 );

}

void fitting::class_line ( const model& m, int32_t index, base::writer& out ) {

	const klass& owner = m.classes [ static_cast < size_t > ( index ) ];

	base::escape_word ( owner.address.get ( ), out );
	out.add ( L" " ).add ( owner.name.get ( ) );

}

void fitting::node_line ( const node& item, base::writer& out ) {

	out.add ( kind_keys [ static_cast < int32_t > ( item.type ) ] ).add ( L" " ).add ( kind_keys [ static_cast < int32_t > ( item.element ) ] ).add ( L" " ).hex ( static_cast < uint64_t > ( item.length < 0 ? 0 : item.length ) ).add ( L" " );

	if ( item.target < 0 )
		out.add ( L"-" );
	else
		out.hex ( static_cast < uint64_t > ( item.target ) );

	out.add ( item.open ? L" 1 " : L" 0 " );
	base::escape_word ( item.name.get ( ), out );

	if ( !item.comment.empty ( ) )
		out.add ( L" " ).add ( item.comment.get ( ) );

}

bool fitting::parse_class ( model& m, uint64_t index, const wchar_t* rest ) {

	if ( index > 4096 || !rest )
		return false;

	while ( m.classes.count ( ) <= static_cast < int32_t > ( index ) )
		m.classes.emplace ( );

	klass& owner = m.classes [ static_cast < size_t > ( index ) ];
	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* word = at;

	while ( *at && *at != L' ' )
		at++;

	base::writer address;

	base::unescape_word ( word, static_cast < int32_t > ( at - word ), address );
	owner.address.set ( address.text ( ) );

	while ( *at == L' ' )
		at++;

	owner.name.set ( at );

	return true;

}

bool fitting::parse_node ( model& m, uint64_t index, const wchar_t* rest ) {

	if ( index >= static_cast < uint64_t > ( m.classes.count ( ) ) || !rest )
		return false;

	const wchar_t* words [ 6 ] = { };
	int32_t lengths [ 6 ] = { };
	const wchar_t* at = rest;

	for ( int32_t w = 0; w < 6; w++ ) {

		while ( *at == L' ' )
			at++;

		if ( !*at )
			return false;

		words [ w ] = at;

		while ( *at && *at != L' ' )
			at++;

		lengths [ w ] = static_cast < int32_t > ( at - words [ w ] );

	}

	if ( *at == L' ' )
		at++;

	auto word_text = [ & ] ( int32_t w, wchar_t* out, int32_t room ) {

		int32_t k = 0;

		for ( ; k < lengths [ w ] && k < room - 1; k++ )
			out [ k ] = words [ w ] [ k ];

		out [ k ] = 0;

	};

	auto hex_word = [ & ] ( int32_t w ) {

		int64_t value = 0;

		for ( int32_t k = 0; k < lengths [ w ]; k++ ) {

			wchar_t c = words [ w ] [ k ];
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				return static_cast < int64_t > ( -1 );

			value = value * 16 + digit;

		}

		return value;

	};

	wchar_t key [ 16 ];
	node made;

	word_text ( 0, key, 16 );
	made.type = kind_from_key ( key );
	word_text ( 1, key, 16 );
	made.element = kind_from_key ( key );
	made.length = static_cast < int32_t > ( hex_word ( 2 ) );
	made.target = lengths [ 3 ] == 1 && words [ 3 ] [ 0 ] == L'-' ? -1 : static_cast < int32_t > ( hex_word ( 3 ) );
	made.open = words [ 4 ] [ 0 ] == L'1';

	base::writer name;

	base::unescape_word ( words [ 5 ], lengths [ 5 ], name );
	made.name.set ( name.text ( ) );
	made.comment.set ( at );

	if ( made.length < 0 || made.length > 65536 )
		made.length = 0;

	m.classes [ static_cast < size_t > ( index ) ].nodes.push ( made );

	return true;

}
