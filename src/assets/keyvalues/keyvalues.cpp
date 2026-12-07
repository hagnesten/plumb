#include "assets/keyvalues/keyvalues.h"
#include "base/strings/strings.h"

bool assets::kv_token ( const uint8_t* data, uint64_t size, uint64_t& at, base::list < wchar_t >& out, bool& quoted ) {

	out.clear ( );
	quoted = false;

	while ( at < size ) {

		uint8_t c = data [ at ];

		if ( c == ' ' || c == '\t' || c == '\r' || c == '\n' ) {

			at++;

			continue;

		}

		if ( c == '/' && at + 1 < size && data [ at + 1 ] == '/' ) {

			while ( at < size && data [ at ] != '\n' )
				at++;

			continue;

		}

		break;

	}

	if ( at >= size )
		return false;

	uint8_t c = data [ at ];

	if ( c == '{' || c == '}' ) {

		out.push ( static_cast < wchar_t > ( c ) );
		out.push ( 0 );
		at++;

		return true;

	}

	base::list < uint8_t > bytes;

	if ( c == '"' ) {

		quoted = true;
		at++;

		while ( at < size && data [ at ] != '"' ) {

			if ( data [ at ] == '\\' && at + 1 < size ) {

				uint8_t e = data [ at + 1 ];

				bytes.push ( e == 'n' ? '\n' : ( e == 't' ? '\t' : e ) );
				at += 2;

				continue;

			}

			bytes.push ( data [ at++ ] );

		}

		at++;

	} else {

		while ( at < size && data [ at ] != ' ' && data [ at ] != '\t' && data [ at ] != '\r' && data [ at ] != '\n' && data [ at ] != '"' && data [ at ] != '{' && data [ at ] != '}' )
			bytes.push ( data [ at++ ] );

	}

	for ( int32_t i = 0; i < bytes.count ( ); ) {

		uint32_t b = bytes [ static_cast < size_t > ( i ) ];
		uint32_t code = b;
		int32_t extra = 0;

		if ( b >= 0xF0 ) {

			code = b & 0x07;
			extra = 3;

		} else if ( b >= 0xE0 ) {

			code = b & 0x0F;
			extra = 2;

		} else if ( b >= 0xC0 ) {

			code = b & 0x1F;
			extra = 1;

		}

		i++;

		for ( int32_t k = 0; k < extra && i < bytes.count ( ); k++, i++ )
			code = ( code << 6 ) | ( bytes [ static_cast < size_t > ( i ) ] & 0x3F );

		out.push ( code > 0xFFFF ? L'?' : static_cast < wchar_t > ( code ) );

	}

	out.push ( 0 );

	return true;

}

bool assets::parse_keyvalues ( const uint8_t* data, uint64_t size, kv_tree& out ) {

	out = kv_tree ( );

	uint64_t at = 0;

	if ( size >= 3 && data [ 0 ] == 0xEF && data [ 1 ] == 0xBB && data [ 2 ] == 0xBF )
		at = 3;

	kv_node& root = out.nodes.emplace ( );

	root.block = true;

	int32_t current = 0;
	int32_t depth = 0;
	base::list < wchar_t > token;
	base::list < wchar_t > value;
	bool quoted = false;

	auto attach = [ & ] ( int32_t parent, int32_t child ) {

		kv_node& owner = out.nodes [ static_cast < size_t > ( parent ) ];

		out.nodes [ static_cast < size_t > ( child ) ].parent = parent;

		if ( owner.last >= 0 )
			out.nodes [ static_cast < size_t > ( owner.last ) ].next = child;
		else
			owner.first = child;

		out.nodes [ static_cast < size_t > ( parent ) ].last = child;

	};

	while ( kv_token ( data, size, at, token, quoted ) ) {

		if ( !quoted && token [ 0 ] == L'}' ) {

			if ( current > 0 ) {

				current = out.nodes [ static_cast < size_t > ( current ) ].parent;
				depth--;

			}

			continue;

		}

		if ( !quoted && token [ 0 ] == L'{' )
			continue;

		if ( !kv_token ( data, size, at, value, quoted ) )
			break;

		if ( !quoted && value [ 0 ] == L'[' && !kv_token ( data, size, at, value, quoted ) )
			break;

		int32_t index = out.nodes.count ( );
		kv_node& made = out.nodes.emplace ( );

		made.key.set ( token.data ( ) );
		attach ( current, index );

		if ( !quoted && value [ 0 ] == L'{' ) {

			out.nodes [ static_cast < size_t > ( index ) ].block = true;

			if ( depth < keyvalues_depth_limit ) {

				current = index;
				depth++;

			}

			continue;

		}

		out.nodes [ static_cast < size_t > ( index ) ].value.set ( value.data ( ) );

		uint64_t peek = at;
		base::list < wchar_t > next;
		bool next_quoted = false;

		if ( kv_token ( data, size, peek, next, next_quoted ) && !next_quoted && next [ 0 ] == L'[' )
			at = peek;

	}

	return out.nodes.count ( ) > 1;

}

int32_t assets::kv_find ( const kv_tree& tree, int32_t node, const wchar_t* key ) {

	if ( node < 0 || node >= tree.nodes.count ( ) )
		return -1;

	for ( int32_t child = tree.nodes [ static_cast < size_t > ( node ) ].first; child >= 0; child = tree.nodes [ static_cast < size_t > ( child ) ].next ) {

		if ( !base::compare_folded ( tree.nodes [ static_cast < size_t > ( child ) ].key.get ( ), key ) )
			return child;

	}

	return -1;

}

const wchar_t* assets::kv_value ( const kv_tree& tree, int32_t node, const wchar_t* key ) {

	int32_t found = kv_find ( tree, node, key );

	return found >= 0 ? tree.nodes [ static_cast < size_t > ( found ) ].value.get ( ) : L"";

}

int32_t assets::kv_path ( const kv_tree& tree, int32_t node, const wchar_t* const* keys, int32_t count ) {

	for ( int32_t i = 0; i < count && node >= 0; i++ )
		node = kv_find ( tree, node, keys [ i ] );

	return node;

}