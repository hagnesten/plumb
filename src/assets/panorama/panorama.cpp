#include "assets/panorama/panorama.h"
#include "assets/resource/resource.h"
#include "assets/source2/source2.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const wchar_t* assets::source_kind_name ( source_kind kind ) {

	switch ( kind ) {

		case source_kind::LAYOUT: return L"Panorama layout";
		case source_kind::STYLE: return L"Panorama style sheet";
		case source_kind::SCRIPT: return L"Panorama script";
		case source_kind::TYPESCRIPT: return L"Panorama TypeScript";
		case source_kind::VECTOR: return L"SVG image";
		case source_kind::KEYVALUES: return L"KeyValues3 data";
		case source_kind::TEXT: return L"Text";
		default: return L"Source";

	}

}

const wchar_t* assets::source_kind_extension ( source_kind kind ) {

	switch ( kind ) {

		case source_kind::LAYOUT: return L".xml";
		case source_kind::STYLE: return L".css";
		case source_kind::SCRIPT: return L".js";
		case source_kind::TYPESCRIPT: return L".ts";
		case source_kind::VECTOR: return L".svg";
		case source_kind::KEYVALUES: return L".kv3";
		default: return L".txt";

	}

}

void assets::append_utf8 ( const uint8_t* data, uint64_t size, base::list < wchar_t >& out ) {

	uint64_t i = 0;

	if ( size >= 3 && data [ 0 ] == 0xEF && data [ 1 ] == 0xBB && data [ 2 ] == 0xBF )
		i = 3;

	while ( i < size && out.count ( ) < source_text_limit ) {

		uint32_t lead = data [ i ];
		uint32_t code = lead;
		int32_t extra = lead >= 0xF0 ? 3 : ( lead >= 0xE0 ? 2 : ( lead >= 0xC0 ? 1 : 0 ) );

		if ( lead >= 0x80 && lead < 0xC0 ) {

			out.push ( L'?' );
			i++;

			continue;

		}

		if ( i + static_cast < uint64_t > ( extra ) >= size && extra > 0 )
			break;

		if ( extra > 0 ) {

			code = lead & ( 0x3F >> extra );

			for ( int32_t k = 1; k <= extra; k++ )
				code = ( code << 6 ) | ( data [ i + static_cast < uint64_t > ( k ) ] & 0x3F );

		}

		i += static_cast < uint64_t > ( extra ) + 1;

		if ( code == 0 || code == '\r' )
			continue;

		if ( code >= 0x10000 ) {

			code -= 0x10000;
			out.push ( static_cast < wchar_t > ( 0xD800 + ( code >> 10 ) ) );
			out.push ( static_cast < wchar_t > ( 0xDC00 + ( code & 0x3FF ) ) );

		} else
			out.push ( static_cast < wchar_t > ( code ) );

	}

}

void assets::append_wide ( const wchar_t* text, base::list < wchar_t >& out ) {

	for ( const wchar_t* at = text; at && *at; at++ )
		out.push ( *at );

}

int32_t assets::kv3_child_named ( const kv3_document& document, int32_t node, const wchar_t* key ) {

	return node < 0 ? -1 : kv3_child ( document, node, key );

}

void assets::layout_attribute_value ( const kv3_document& document, int32_t value, base::list < wchar_t >& out ) {

	const wchar_t* type = value >= 0 ? kv3_string ( document, value, L"eType" ) : nullptr;
	const wchar_t* text = value >= 0 ? kv3_string ( document, value, L"name" ) : nullptr;

	out.push ( L'"' );

	if ( type && base::same_text ( type, L"REFERENCE_COMPILED" ) )
		append_wide ( L"s2r://", out );
	else if ( type && base::same_text ( type, L"REFERENCE_PASSTHROUGH" ) )
		append_wide ( L"file://", out );

	for ( const wchar_t* at = text; at && *at; at++ ) {

		if ( *at == L'&' )
			append_wide ( L"&amp;", out );
		else if ( *at == L'<' )
			append_wide ( L"&lt;", out );
		else if ( *at == L'>' )
			append_wide ( L"&gt;", out );
		else if ( *at == L'"' )
			append_wide ( L"&quot;", out );
		else
			out.push ( *at );

	}

	out.push ( L'"' );

}

void assets::layout_node ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out ) {

	if ( node < 0 || depth > kv3_depth_limit || out.count ( ) > source_text_limit )
		return;

	const wchar_t* type = kv3_string ( document, node, L"eType" );
	const wchar_t* name = kv3_string ( document, node, L"name" );
	base::list < int32_t > attributes;
	base::list < int32_t > children;
	int32_t list = kv3_child_named ( document, node, L"vecChildren" );
	int32_t single = kv3_child_named ( document, node, L"child" );

	if ( list >= 0 ) {

		for ( int32_t i = 0; i < kv3_count ( document, list ); i++ ) {

			int32_t item = kv3_element ( document, list, i );
			const wchar_t* item_type = kv3_string ( document, item, L"eType" );

			if ( item_type && base::same_text ( item_type, L"PANEL_ATTRIBUTE" ) )
				attributes.push ( item );
			else
				children.push ( item );

		}

	} else if ( single >= 0 )
		children.push ( single );

	for ( int32_t i = 0; i < depth; i++ )
		append_wide ( L"    ", out );

	if ( type && base::same_text ( type, L"INCLUDE" ) ) {

		append_wide ( L"<include src=", out );
		layout_attribute_value ( document, single, out );
		append_wide ( L" />\n", out );

		return;

	}

	if ( type && base::same_text ( type, L"SCRIPT_BODY" ) ) {

		append_wide ( L"<script><![CDATA[", out );
		append_wide ( name, out );
		append_wide ( L"]]></script>\n", out );

		return;

	}

	const wchar_t* tag = name ? name : L"panel";

	if ( type && base::same_text ( type, L"ROOT" ) )
		tag = L"root";
	else if ( type && base::same_text ( type, L"STYLES" ) )
		tag = L"styles";
	else if ( type && base::same_text ( type, L"SCRIPTS" ) )
		tag = L"scripts";
	else if ( type && base::same_text ( type, L"SNIPPETS" ) )
		tag = L"snippets";
	else if ( type && base::same_text ( type, L"SNIPPET" ) )
		tag = L"snippet";

	out.push ( L'<' );
	append_wide ( tag, out );

	if ( type && base::same_text ( type, L"SNIPPET" ) ) {

		append_wide ( L" name=\"", out );
		append_wide ( name, out );
		out.push ( L'"' );

	}

	for ( int32_t attribute : attributes ) {

		out.push ( L' ' );
		append_wide ( kv3_string ( document, attribute, L"name" ), out );
		out.push ( L'=' );
		layout_attribute_value ( document, kv3_child_named ( document, attribute, L"child" ), out );

	}

	if ( children.empty ( ) ) {

		append_wide ( L" />\n", out );

		return;

	}

	append_wide ( L">\n", out );

	for ( int32_t child : children )
		layout_node ( document, child, depth + 1, out );

	for ( int32_t i = 0; i < depth; i++ )
		append_wide ( L"    ", out );

	append_wide ( L"</", out );
	append_wide ( tag, out );
	append_wide ( L">\n", out );

}

void assets::append_number ( const base::writer& number, base::list < wchar_t >& out ) {

	for ( const wchar_t* at = number.text ( ); *at; at++ )
		out.push ( *at == 0x2212 ? L'-' : *at );

}

void assets::kv3_text_scalar ( const kv3_document& document, int32_t node, base::list < wchar_t >& out ) {

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind == kv3_kind::STRING ) {

		const wchar_t* text = kv3_string ( document, node, nullptr );

		out.push ( L'"' );

		for ( const wchar_t* at = text; at && *at; at++ ) {

			if ( *at == L'\n' )
				append_wide ( L"\\n", out );
			else if ( *at == L'\r' )
				append_wide ( L"\\r", out );
			else if ( *at == L'\t' )
				append_wide ( L"\\t", out );
			else if ( *at == L'"' )
				append_wide ( L"\\\"", out );
			else if ( *at == L'\\' )
				append_wide ( L"\\\\", out );
			else
				out.push ( *at );

		}

		out.push ( L'"' );

	} else if ( item.kind == kv3_kind::REAL ) {

		base::writer number;

		number.fixed ( item.real, 6 );

		int32_t length = number.size ( );
		const wchar_t* text = number.text ( );
		int32_t dot = -1;

		for ( int32_t i = 0; i < length; i++ )
			dot = text [ i ] == L'.' ? i : dot;

		while ( dot >= 0 && length > dot + 2 && text [ length - 1 ] == L'0' )
			length--;

		for ( int32_t i = 0; i < length; i++ )
			out.push ( text [ i ] == 0x2212 ? L'-' : text [ i ] );

	} else if ( item.kind == kv3_kind::INTEGER )
		append_number ( base::writer ( ).number ( item.integer ), out );
	else if ( item.kind == kv3_kind::BOOLEAN )
		append_wide ( item.integer ? L"true" : L"false", out );
	else if ( item.kind == kv3_kind::BLOB ) {

		append_wide ( L"#[", out );

		if ( item.integer >= 0 && item.integer < document.blobs.count ( ) )
			for ( uint8_t value : document.blobs [ static_cast < size_t > ( item.integer ) ] )
				append_wide ( base::writer ( ).add ( L" " ).hex ( value, 2 ).text ( ), out );

		append_wide ( L" ]", out );

	} else
		append_wide ( L"null", out );

}

void assets::kv3_text ( const kv3_document& document, int32_t node, int32_t depth, base::list < wchar_t >& out ) {

	if ( node < 0 || node >= document.nodes.count ( ) || depth > kv3_depth_limit || out.count ( ) > source_text_limit )
		return;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	auto indent = [ & ] ( int32_t level ) {

		for ( int32_t i = 0; i < level; i++ )
			out.push ( L'\t' );

	};

	if ( item.kind == kv3_kind::OBJECT ) {

		append_wide ( L"{\n", out );

		for ( int32_t i = 0; i < item.count; i++ ) {

			int32_t child = document.links [ static_cast < size_t > ( item.first + i ) ];
			const wchar_t* key = kv3_key ( document, child );
			bool plain = key && *key;

			for ( const wchar_t* at = key; at && *at; at++ )
				plain = plain && ( ( *at >= L'a' && *at <= L'z' ) || ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' || *at == L'.' );

			indent ( depth + 1 );

			if ( !plain )
				out.push ( L'"' );

			append_wide ( key, out );

			if ( !plain )
				out.push ( L'"' );

			append_wide ( L" = ", out );
			kv3_text ( document, child, depth + 1, out );
			out.push ( L'\n' );

		}

		indent ( depth );
		out.push ( L'}' );

		return;

	}

	if ( item.kind == kv3_kind::ARRAY ) {

		bool inline_list = item.count <= 16;

		for ( int32_t i = 0; i < item.count && inline_list; i++ ) {

			kv3_kind kind = document.nodes [ static_cast < size_t > ( document.links [ static_cast < size_t > ( item.first + i ) ] ) ].kind;

			inline_list = kind == kv3_kind::INTEGER || kind == kv3_kind::REAL || kind == kv3_kind::BOOLEAN;

		}

		if ( item.count == 0 ) {

			append_wide ( L"[  ]", out );

			return;

		}

		if ( inline_list ) {

			append_wide ( L"[ ", out );

			for ( int32_t i = 0; i < item.count; i++ ) {

				if ( i )
					append_wide ( L", ", out );

				kv3_text_scalar ( document, document.links [ static_cast < size_t > ( item.first + i ) ], out );

			}

			append_wide ( L" ]", out );

			return;

		}

		append_wide ( L"[\n", out );

		for ( int32_t i = 0; i < item.count; i++ ) {

			indent ( depth + 1 );
			kv3_text ( document, document.links [ static_cast < size_t > ( item.first + i ) ], depth + 1, out );
			append_wide ( L",\n", out );

		}

		indent ( depth );
		out.push ( L']' );

		return;

	}

	kv3_text_scalar ( document, node, out );

}

void assets::format_css ( base::list < wchar_t >& text ) {

	int32_t breaks = 0;

	for ( wchar_t ch : text )
		breaks += ch == L'\n' ? 1 : 0;

	if ( breaks > 2 )
		return;

	base::list < wchar_t > out;
	int32_t depth = 0;
	wchar_t quote = 0;
	bool fresh = true;

	auto indent = [ & ] ( ) {

		for ( int32_t i = 0; i < depth; i++ )
			out.push ( L'\t' );

	};

	for ( wchar_t ch : text ) {

		if ( quote ) {

			out.push ( ch );
			quote = ch == quote ? 0 : quote;

			continue;

		}

		if ( ch == L'\n' )
			ch = L' ';

		if ( ch == L' ' && fresh )
			continue;

		if ( ch == L'{' ) {

			while ( !out.empty ( ) && out [ out.count ( ) - 1 ] == L' ' )
				out.resize ( out.count ( ) - 1 );

			append_wide ( L" {\n", out );
			depth++;
			fresh = true;

			continue;

		}

		if ( ch == L';' ) {

			append_wide ( L";\n", out );
			fresh = true;

			continue;

		}

		if ( ch == L'}' ) {

			if ( !fresh )
				append_wide ( L";\n", out );

			depth = base::max ( depth - 1, 0 );
			indent ( );
			append_wide ( depth == 0 ? L"}\n\n" : L"}\n", out );
			fresh = true;

			continue;

		}

		if ( fresh ) {

			indent ( );
			fresh = false;

		}

		if ( ch == L'"' || ch == L'\'' )
			quote = ch;

		out.push ( ch );

	}

	text = static_cast < base::list < wchar_t >&& > ( out );

}

bool assets::panorama_source ( const uint8_t* data, uint64_t size, const wchar_t* path, source_kind& kind, base::list < wchar_t >& out ) {

	out.clear ( );
	kind = source_kind::NONE;

	if ( ends_with_folded ( path, L".vxml_c" ) )
		kind = source_kind::LAYOUT;
	else if ( ends_with_folded ( path, L".vcss_c" ) )
		kind = source_kind::STYLE;
	else if ( ends_with_folded ( path, L".vjs_c" ) )
		kind = source_kind::SCRIPT;
	else if ( ends_with_folded ( path, L".vts_c" ) || ends_with_folded ( path, L".vtsx_c" ) )
		kind = source_kind::TYPESCRIPT;
	else if ( ends_with_folded ( path, L".vsvg_c" ) )
		kind = source_kind::VECTOR;
	else
		return false;

	resource_info resource;
	uint64_t offset = 0;
	uint64_t length = 0;

	if ( !read_resource ( data, size, resource ) )
		return false;

	if ( kind == source_kind::LAYOUT && find_resource_block ( data, size, "LaCo", offset, length ) ) {

		kv3_document layout;
		int32_t ast = -1;

		if ( parse_kv3 ( data + offset, length, layout ) && ( ast = kv3_child_named ( layout, kv3_child_named ( layout, 0, L"m_AST" ), L"m_pRoot" ) ) >= 0 ) {

			layout_node ( layout, ast, 0, out );

			return !out.empty ( );

		}

	}

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || offset + length > size )
		return false;

	const uint8_t* at = data + offset;
	const uint8_t* end = at + length;
	bool plain = ( kind == source_kind::SCRIPT && resource.version >= 4 ) || ( kind == source_kind::TYPESCRIPT && resource.version >= 2 );

	if ( !plain ) {

		if ( length < 6 )
			return false;

		uint32_t images = read_u16 ( at + 4 );

		at += 6;

		for ( uint32_t i = 0; i < images && at < end; i++ ) {

			while ( at < end && *at )
				at++;

			at += 1 + 4 + ( resource.version >= 3 ? 4 : 0 );

		}

		if ( at > end )
			return false;

	}

	append_utf8 ( at, static_cast < uint64_t > ( end - at ), out );

	if ( kind == source_kind::STYLE )
		format_css ( out );

	return !out.empty ( );

}

bool assets::keyvalues_source ( const uint8_t* data, uint64_t size, base::list < wchar_t >& out ) {

	out.clear ( );

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document document;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || length == 0 || !parse_kv3 ( data + offset, length, document ) || document.nodes.empty ( ) )
		return false;

	append_wide ( L"<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->\n", out );
	kv3_text ( document, 0, 0, out );
	out.push ( L'\n' );

	return true;

}