#include "assets/kv3_edit/kv3_edit.h"
#include "assets/kv3_numbers/kv3_numbers.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

int32_t assets::tree_copy_node ( const kv3_document& document, int32_t node, int32_t parent, kv3_tree& out ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return -1;

	const kv3_node& source = document.nodes [ static_cast < size_t > ( node ) ];
	int32_t index = out.items.count ( );
	kv3_item& made = out.items.emplace ( );

	made.kind = source.kind;
	made.integer = source.integer;
	made.real = source.type == kv3_type_float ? kv3_float_canonical ( source.real ) : source.real;
	made.type = source.type;
	made.flag = source.flag;
	made.element = source.element;
	made.parent = parent;
	made.id = out.next_id++;

	if ( source.key >= 0 && source.key < document.strings.count ( ) ) {

		made.keyed = true;
		made.key = document.strings [ static_cast < size_t > ( source.key ) ];

	}

	if ( source.kind == kv3_kind::STRING && source.integer >= 0 && source.integer < document.strings.count ( ) )
		made.text = document.strings [ static_cast < size_t > ( source.integer ) ];

	if ( source.kind == kv3_kind::BLOB && source.integer >= 0 && source.integer < document.blobs.count ( ) )
		made.blob = document.blobs [ static_cast < size_t > ( source.integer ) ];

	for ( int32_t i = 0; i < source.count; i++ ) {

		int32_t child = tree_copy_node ( document, document.links [ static_cast < size_t > ( source.first + i ) ], index, out );

		if ( child >= 0 )
			out.items [ static_cast < size_t > ( index ) ].children.push ( child );

	}

	return index;

}

bool assets::tree_from_document ( const kv3_document& document, kv3_tree& out ) {

	out = kv3_tree ( );

	if ( document.nodes.empty ( ) )
		return false;

	out.root = tree_copy_node ( document, 0, -1, out );

	return out.root >= 0;

}

int32_t assets::tree_emit_node ( const kv3_tree& tree, int32_t item, kv3_document& out ) {

	const kv3_item& source = tree.items [ static_cast < size_t > ( item ) ];
	int32_t index = out.nodes.count ( );
	kv3_node& made = out.nodes.emplace ( );

	made.kind = source.kind;
	made.integer = source.integer;
	made.real = source.real;
	made.type = source.type;
	made.flag = source.flag;
	made.element = source.element;

	if ( source.keyed ) {

		out.strings.push ( source.key );
		out.nodes [ static_cast < size_t > ( index ) ].key = out.strings.count ( ) - 1;

	}

	if ( source.kind == kv3_kind::STRING ) {

		out.strings.push ( source.text );
		out.nodes [ static_cast < size_t > ( index ) ].integer = out.strings.count ( ) - 1;

	}

	if ( source.kind == kv3_kind::BLOB ) {

		out.blobs.push ( source.blob );
		out.nodes [ static_cast < size_t > ( index ) ].integer = out.blobs.count ( ) - 1;

	}

	base::list < int32_t > emitted;

	for ( int32_t child : source.children )
		if ( child >= 0 && child < tree.items.count ( ) && tree.items [ static_cast < size_t > ( child ) ].alive )
			emitted.push ( tree_emit_node ( tree, child, out ) );

	out.nodes [ static_cast < size_t > ( index ) ].first = out.links.count ( );
	out.nodes [ static_cast < size_t > ( index ) ].count = emitted.count ( );

	for ( int32_t child : emitted )
		out.links.push ( child );

	return index;

}

void assets::tree_to_document ( const kv3_tree& tree, kv3_document& out ) {

	out = kv3_document ( );

	if ( tree.root >= 0 && tree.root < tree.items.count ( ) )
		tree_emit_node ( tree, tree.root, out );

}

int32_t assets::tree_add ( kv3_tree& tree, int32_t parent, int32_t position, kv3_kind kind, const wchar_t* key ) {

	if ( parent < 0 || parent >= tree.items.count ( ) )
		return -1;

	int32_t index = tree.items.count ( );
	kv3_item& made = tree.items.emplace ( );

	made.kind = kind;
	made.parent = parent;
	made.id = tree.next_id++;

	if ( key ) {

		made.keyed = true;
		made.key.set ( key );

	}

	base::list < int32_t >& siblings = tree.items [ static_cast < size_t > ( parent ) ].children;
	int32_t at = position < 0 || position > siblings.count ( ) ? siblings.count ( ) : position;

	siblings.push ( 0 );

	for ( int32_t i = siblings.count ( ) - 1; i > at; i-- )
		siblings [ static_cast < size_t > ( i ) ] = siblings [ static_cast < size_t > ( i - 1 ) ];

	siblings [ static_cast < size_t > ( at ) ] = index;

	return index;

}

int32_t assets::tree_child ( const kv3_tree& tree, int32_t item, const wchar_t* key ) {

	if ( item < 0 || item >= tree.items.count ( ) || !key )
		return -1;

	for ( int32_t child : tree.items [ static_cast < size_t > ( item ) ].children ) {

		const kv3_item& candidate = tree.items [ static_cast < size_t > ( child ) ];

		if ( candidate.alive && candidate.keyed && base::same_text ( candidate.key.get ( ), key ) )
			return child;

	}

	return -1;

}

int32_t assets::tree_find_id ( const kv3_tree& tree, uint32_t id ) {

	for ( int32_t i = 0; i < tree.items.count ( ); i++ )
		if ( tree.items [ static_cast < size_t > ( i ) ].alive && tree.items [ static_cast < size_t > ( i ) ].id == id )
			return i;

	return -1;

}

int32_t assets::tree_position ( const kv3_tree& tree, int32_t item ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return -1;

	int32_t parent = tree.items [ static_cast < size_t > ( item ) ].parent;

	if ( parent < 0 )
		return -1;

	const base::list < int32_t >& siblings = tree.items [ static_cast < size_t > ( parent ) ].children;

	for ( int32_t i = 0; i < siblings.count ( ); i++ )
		if ( siblings [ static_cast < size_t > ( i ) ] == item )
			return i;

	return -1;

}

void assets::tree_remove ( kv3_tree& tree, int32_t item ) {

	int32_t at = tree_position ( tree, item );

	if ( at < 0 )
		return;

	base::list < int32_t >& siblings = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( item ) ].parent ) ].children;

	for ( int32_t i = at; i + 1 < siblings.count ( ); i++ )
		siblings [ static_cast < size_t > ( i ) ] = siblings [ static_cast < size_t > ( i + 1 ) ];

	siblings.resize ( siblings.count ( ) - 1 );

	base::list < int32_t > pending;

	pending.push ( item );

	while ( !pending.empty ( ) ) {

		int32_t next = pending [ pending.count ( ) - 1 ];

		pending.resize ( pending.count ( ) - 1 );
		tree.items [ static_cast < size_t > ( next ) ].alive = false;

		for ( int32_t child : tree.items [ static_cast < size_t > ( next ) ].children )
			pending.push ( child );

	}

}

bool assets::tree_move ( kv3_tree& tree, int32_t item, int32_t parent, int32_t position ) {

	int32_t at = tree_position ( tree, item );

	if ( at < 0 || parent < 0 || parent >= tree.items.count ( ) )
		return false;

	for ( int32_t up = parent; up >= 0; up = tree.items [ static_cast < size_t > ( up ) ].parent )
		if ( up == item )
			return false;

	int32_t old_parent = tree.items [ static_cast < size_t > ( item ) ].parent;
	base::list < int32_t >& old_siblings = tree.items [ static_cast < size_t > ( old_parent ) ].children;

	for ( int32_t i = at; i + 1 < old_siblings.count ( ); i++ )
		old_siblings [ static_cast < size_t > ( i ) ] = old_siblings [ static_cast < size_t > ( i + 1 ) ];

	old_siblings.resize ( old_siblings.count ( ) - 1 );

	base::list < int32_t >& siblings = tree.items [ static_cast < size_t > ( parent ) ].children;
	int32_t place = position < 0 || position > siblings.count ( ) ? siblings.count ( ) : position;

	siblings.push ( 0 );

	for ( int32_t i = siblings.count ( ) - 1; i > place; i-- )
		siblings [ static_cast < size_t > ( i ) ] = siblings [ static_cast < size_t > ( i - 1 ) ];

	siblings [ static_cast < size_t > ( place ) ] = item;
	tree.items [ static_cast < size_t > ( item ) ].parent = parent;

	return true;

}

int32_t assets::tree_clone ( const kv3_tree& source, int32_t item, kv3_tree& target, int32_t parent, int32_t position ) {

	if ( item < 0 || item >= source.items.count ( ) || !source.items [ static_cast < size_t > ( item ) ].alive )
		return -1;

	kv3_item original = source.items [ static_cast < size_t > ( item ) ];
	int32_t made = parent >= 0 ? tree_add ( target, parent, position, original.kind, original.keyed ? original.key.get ( ) : nullptr ) : -1;

	if ( parent < 0 ) {

		made = target.items.count ( );

		kv3_item& top = target.items.emplace ( );

		top.kind = original.kind;
		top.keyed = original.keyed;
		top.key = original.key;
		top.id = target.next_id++;
		target.root = made;

	}

	if ( made < 0 )
		return -1;

	kv3_item& copy = target.items [ static_cast < size_t > ( made ) ];

	copy.integer = original.integer;
	copy.real = original.real;
	copy.text = original.text;
	copy.blob = original.blob;
	copy.type = original.type;
	copy.flag = original.flag;
	copy.element = original.element;

	base::list < int32_t > children = original.children;

	for ( int32_t child : children )
		tree_clone ( source, child, target, made, -1 );

	return made;

}

const wchar_t* assets::tree_string ( const kv3_tree& tree, int32_t item, const wchar_t* key ) {

	int32_t child = key ? tree_child ( tree, item, key ) : item;

	if ( child < 0 || child >= tree.items.count ( ) || tree.items [ static_cast < size_t > ( child ) ].kind != kv3_kind::STRING )
		return L"";

	const wchar_t* text = tree.items [ static_cast < size_t > ( child ) ].text.get ( );

	return text ? text : L"";

}

double assets::tree_number ( const kv3_tree& tree, int32_t item, const wchar_t* key, double fallback ) {

	int32_t child = key ? tree_child ( tree, item, key ) : item;

	if ( child < 0 || child >= tree.items.count ( ) )
		return fallback;

	const kv3_item& found = tree.items [ static_cast < size_t > ( child ) ];

	if ( found.kind == kv3_kind::REAL )
		return found.real;

	if ( found.kind == kv3_kind::INTEGER || found.kind == kv3_kind::BOOLEAN )
		return static_cast < double > ( found.integer );

	return fallback;

}

void assets::tree_set_number ( kv3_tree& tree, int32_t item, double value ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return;

	kv3_item& target = tree.items [ static_cast < size_t > ( item ) ];
	int64_t whole = static_cast < int64_t > ( value );

	if ( target.kind == kv3_kind::INTEGER && static_cast < double > ( whole ) == value ) {

		target.integer = whole;

		return;

	}

	target.kind = kv3_kind::REAL;
	target.real = value;

}

void assets::tree_set_string ( kv3_tree& tree, int32_t item, const wchar_t* value ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return;

	tree.items [ static_cast < size_t > ( item ) ].kind = kv3_kind::STRING;
	tree.items [ static_cast < size_t > ( item ) ].text.set ( value ? value : L"" );

}

void assets::tree_set_bool ( kv3_tree& tree, int32_t item, bool value ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return;

	tree.items [ static_cast < size_t > ( item ) ].kind = kv3_kind::BOOLEAN;
	tree.items [ static_cast < size_t > ( item ) ].integer = value ? 1 : 0;

}

int32_t assets::tree_live_count ( const kv3_tree& tree ) {

	int32_t total = 0;

	for ( const kv3_item& item : tree.items )
		total += item.alive ? 1 : 0;

	return total;

}