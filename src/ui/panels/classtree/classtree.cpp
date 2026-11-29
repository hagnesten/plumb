#include "ui/panels/classtree/classtree.h"
#include "ui/core/app/app.h"
#include "loader/dex/dex.h"
#include "loader/jvm/classfile/classfile.h"
#include "loader/jvm/names/names.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

void ui::classtree_put_access ( uint32_t access, bool method, base::writer& out ) {

	base::writer words;

	loader::jvm::access_text ( static_cast < uint16_t > ( access ), method, words );

	int32_t length = words.size ( );

	while ( length > 0 && words.text ( ) [ length - 1 ] == L' ' )
		length--;

	for ( int32_t i = 0; i < length; i++ )
		out.add ( words.text ( ) [ i ] );

}

void ui::classtree_class_side ( uint32_t access, base::writer& out ) {

	if ( access & 0x0001 )
		out.add ( L"public " );

	if ( access & 0x0002 )
		out.add ( L"private " );

	if ( access & 0x0004 )
		out.add ( L"protected " );

	if ( access & 0x0008 )
		out.add ( L"static " );

	if ( ( access & 0x0010 ) && !( access & 0x4000 ) )
		out.add ( L"final " );

	if ( ( access & 0x0400 ) && !( access & 0x0200 ) )
		out.add ( L"abstract " );

	if ( access & 0x2000 )
		out.add ( L"annotation" );
	else if ( access & 0x0200 )
		out.add ( L"interface" );
	else if ( access & 0x4000 )
		out.add ( L"enum" );
	else
		out.add ( L"class" );

}

bool ui::classtree_descriptor ( const wchar_t*& at, base::writer& out ) {

	int32_t dimensions = 0;

	while ( *at == L'[' ) {

		dimensions++;
		at++;

	}

	wchar_t kind = *at;

	if ( !kind )
		return false;

	at++;

	switch ( kind ) {

		case L'B':
			out.add ( L"byte" );
			break;

		case L'C':
			out.add ( L"char" );
			break;

		case L'D':
			out.add ( L"double" );
			break;

		case L'F':
			out.add ( L"float" );
			break;

		case L'I':
			out.add ( L"int" );
			break;

		case L'J':
			out.add ( L"long" );
			break;

		case L'S':
			out.add ( L"short" );
			break;

		case L'Z':
			out.add ( L"boolean" );
			break;

		case L'V':
			out.add ( L"void" );
			break;

		case L'L': {

			const wchar_t* last = at;

			while ( *at && *at != L';' ) {

				if ( *at == L'/' )
					last = at + 1;

				at++;

			}

			if ( !*at )
				return false;

			for ( const wchar_t* c = last; c < at; c++ )
				out.add ( *c == L'$' ? L'.' : *c );

			at++;

			break;

		}

		default:
			return false;

	}

	for ( int32_t i = 0; i < dimensions; i++ )
		out.add ( L"[]" );

	return true;

}

void ui::classtree_add_type ( classtree_state& tree, const wchar_t* binary, uint64_t code, uint32_t access, uint32_t part, uint32_t index ) {

	classtree_type& made = tree.types.emplace ( );
	int32_t slash = -1;
	base::writer package;

	made.code = code;
	made.access = access;
	made.part = part;
	made.index = index;

	for ( int32_t i = 0; binary [ i ]; i++ ) {

		if ( binary [ i ] == L'/' )
			slash = i;

	}

	for ( int32_t i = 0; i < slash; i++ )
		package.add ( binary [ i ] == L'/' ? L'.' : binary [ i ] );

	tree.full_names.push ( base::text ( binary ) );
	tree.names.push ( base::text ( binary + slash + 1 ) );
	tree.packages.push ( base::text ( package.text ( ) ) );

}

void ui::classtree_read_jvm ( classtree_state& tree, const loader::jvm::model& source, uint64_t image ) {

	tree.source = &source;
	tree.dex = false;

	for ( int32_t c = 0; c < source.classes.count ( ); c++ ) {

		const loader::jvm::class_info& item = source.classes [ static_cast < size_t > ( c ) ];
		const uint8_t* at = nullptr;
		uint32_t length = 0;
		base::writer name;

		if ( source.class_name ( c, item.this_class, at, length ) && length )
			loader::jvm::put_modified ( name, at, length, false );
		else
			name.add ( L"?" );

		classtree_add_type ( tree, name.text ( ), image + item.offset, item.access, 0, static_cast < uint32_t > ( c ) );

	}

	for ( int32_t i = 0; i < source.fields.count ( ); i++ ) {

		const loader::jvm::field_info& item = source.fields [ static_cast < size_t > ( i ) ];

		if ( item.owner < 0 || item.owner >= tree.types.count ( ) )
			continue;

		classtree_member& made = tree.members.emplace ( );

		made.index = static_cast < uint32_t > ( i );
		made.access = item.access;
		made.owner = item.owner;
		made.code = tree.types [ static_cast < size_t > ( item.owner ) ].code;

	}

	for ( int32_t i = 0; i < source.methods.count ( ); i++ ) {

		const loader::jvm::method_info& item = source.methods [ static_cast < size_t > ( i ) ];

		if ( item.owner < 0 || item.owner >= tree.types.count ( ) )
			continue;

		classtree_member& made = tree.members.emplace ( );

		made.index = static_cast < uint32_t > ( i );
		made.access = item.access;
		made.owner = item.owner;
		made.method = true;
		made.body = item.body;
		made.code = item.body ? image + item.code : tree.types [ static_cast < size_t > ( item.owner ) ].code;

	}

}

void ui::classtree_read_dex ( classtree_state& tree, const loader::dex_image& image ) {

	tree.source = &image;
	tree.dex = true;

	for ( uint32_t p = 0; p < image.parts.size ( ); p++ ) {

		const loader::dex_part& part = image.parts [ p ];

		for ( uint32_t c = 0; c < part.class_count; c++ ) {

			uint64_t def = part.class_defs + c * 32ull;
			uint32_t class_index = loader::dex_u32 ( part, def );
			uint32_t data_off = loader::dex_u32 ( part, def + 24 );
			int32_t owner = tree.types.count ( );
			base::writer descriptor;
			base::writer binary;

			loader::dex_type ( part, class_index, descriptor );

			const wchar_t* text = descriptor.text ( );
			int32_t length = descriptor.size ( );

			if ( length > 2 && text [ 0 ] == L'L' && text [ length - 1 ] == L';' ) {

				for ( int32_t i = 1; i < length - 1; i++ )
					binary.add ( text [ i ] );

			} else
				binary.add ( text );

			classtree_add_type ( tree, binary.text ( ), part.offset + def, loader::dex_u32 ( part, def + 4 ), p, class_index );

			if ( !data_off || data_off >= part.size )
				continue;

			uint64_t type_code = tree.types [ static_cast < size_t > ( owner ) ].code;
			loader::dex_cursor r;

			r.data = part.data + part.offset;
			r.size = part.size;
			r.at = data_off;

			uint32_t statics = r.uleb ( );
			uint32_t instances = r.uleb ( );
			uint32_t directs = r.uleb ( );
			uint32_t virtuals = r.uleb ( );
			uint32_t field = 0;

			for ( uint32_t f = 0; f < statics + instances && !r.failed; f++ ) {

				if ( f == statics )
					field = 0;

				field += r.uleb ( );

				uint32_t access = r.uleb ( );

				if ( r.failed )
					break;

				classtree_member& made = tree.members.emplace ( );

				made.index = field;
				made.part = p;
				made.access = access;
				made.owner = owner;
				made.code = field < part.field_count ? part.offset + part.field_ids + field * 8ull : type_code;

			}

			uint32_t method = 0;

			for ( uint32_t m = 0; m < directs + virtuals && !r.failed; m++ ) {

				if ( m == directs )
					method = 0;

				method += r.uleb ( );

				uint32_t access = r.uleb ( );
				uint32_t code = r.uleb ( );

				if ( r.failed )
					break;

				classtree_member& made = tree.members.emplace ( );

				made.index = method;
				made.part = p;
				made.access = access;
				made.owner = owner;
				made.method = true;
				made.body = code && code < part.size;

				if ( made.body )
					made.code = part.offset + code;
				else
					made.code = method < part.method_count ? part.offset + part.method_ids + method * 8ull : type_code;

			}

		}

	}

}

void ui::classtree_nest ( classtree_state& tree ) {

	int32_t types = tree.types.count ( );
	base::list < int32_t > order;

	for ( int32_t t = 0; t < types; t++ )
		order.push ( t );

	auto ordinal = [ ] ( const wchar_t* a, const wchar_t* b ) {

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		return static_cast < int32_t > ( *a ) - static_cast < int32_t > ( *b );

	};

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) { return ordinal ( tree.full_names [ static_cast < size_t > ( a ) ].get ( ), tree.full_names [ static_cast < size_t > ( b ) ].get ( ) ) < 0; } );

	base::list < int32_t > cut;

	cut.fill ( static_cast < size_t > ( types ), -1 );

	for ( int32_t t = 0; t < types; t++ ) {

		const wchar_t* full = tree.full_names [ static_cast < size_t > ( t ) ].get ( );
		int32_t length = tree.full_names [ static_cast < size_t > ( t ) ].size ( );
		int32_t dollar = -1;

		for ( int32_t i = length - 2; i > 0 && full [ i ] != L'/'; i-- ) {

			if ( full [ i ] == L'$' && full [ i - 1 ] != L'/' && full [ i - 1 ] != L'$' ) {

				dollar = i;

				break;

			}

		}

		if ( dollar < 0 || dollar > 1000 )
			continue;

		wchar_t key [ 1024 ];

		for ( int32_t i = 0; i < dollar; i++ )
			key [ i ] = full [ i ];

		key [ dollar ] = 0;

		int32_t low = 0;
		int32_t high = types - 1;

		while ( low <= high ) {

			int32_t middle = ( low + high ) / 2;
			int32_t found = order [ static_cast < size_t > ( middle ) ];
			int32_t side = ordinal ( tree.full_names [ static_cast < size_t > ( found ) ].get ( ), key );

			if ( side == 0 ) {

				if ( found != t ) {

					tree.types [ static_cast < size_t > ( t ) ].outer = found;
					cut [ static_cast < size_t > ( t ) ] = dollar;

				}

				break;

			}

			if ( side < 0 )
				low = middle + 1;
			else
				high = middle - 1;

		}

	}

	for ( int32_t t = 0; t < types; t++ ) {

		if ( cut [ static_cast < size_t > ( t ) ] >= 0 )
			tree.names [ static_cast < size_t > ( t ) ].set ( tree.full_names [ static_cast < size_t > ( t ) ].get ( ) + cut [ static_cast < size_t > ( t ) ] + 1 );

	}

}

void ui::classtree_member_name ( const classtree_state& tree, const classtree_member& item, base::writer& out ) {

	if ( !tree.dex ) {

		const loader::jvm::model& source = *static_cast < const loader::jvm::model* > ( tree.source );

		if ( item.method )
			loader::jvm::put_utf8 ( source, item.owner, source.methods [ static_cast < size_t > ( item.index ) ].name, out, false );
		else
			loader::jvm::put_utf8 ( source, item.owner, source.fields [ static_cast < size_t > ( item.index ) ].name, out, false );

		return;

	}

	const loader::dex_image& image = *static_cast < const loader::dex_image* > ( tree.source );
	const loader::dex_part& part = image.parts [ item.part ];

	if ( item.method && item.index < part.method_count )
		loader::dex_string ( part, loader::dex_u32 ( part, part.method_ids + item.index * 8ull + 4 ), out, false );
	else if ( !item.method && item.index < part.field_count )
		loader::dex_string ( part, loader::dex_u32 ( part, part.field_ids + item.index * 8ull + 4 ), out, false );
	else
		out.add ( item.method ? L"method@" : L"field@" ).number ( item.index );

}

void ui::classtree_member_text ( const classtree_state& tree, const classtree_member& item, base::writer& text, base::writer& side ) {

	base::writer name;
	base::writer shape;

	classtree_member_name ( tree, item, name );

	bool special = item.method && ( base::same_text ( name.text ( ), L"<init>" ) || base::same_text ( name.text ( ), L"<clinit>" ) );

	if ( !tree.dex ) {

		const loader::jvm::model& source = *static_cast < const loader::jvm::model* > ( tree.source );
		uint16_t descriptor = item.method ? source.methods [ static_cast < size_t > ( item.index ) ].descriptor : source.fields [ static_cast < size_t > ( item.index ) ].descriptor;
		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( source.utf8 ( item.owner, descriptor, at, length ) )
			loader::jvm::put_modified ( shape, at, length, false );

	} else {

		const loader::dex_image& image = *static_cast < const loader::dex_image* > ( tree.source );
		const loader::dex_part& part = image.parts [ item.part ];

		if ( item.method && item.index < part.method_count )
			loader::dex_proto ( part, loader::dex_u16 ( part, part.method_ids + item.index * 8ull + 2 ), shape );
		else if ( !item.method && item.index < part.field_count )
			loader::dex_type ( part, loader::dex_u16 ( part, part.field_ids + item.index * 8ull + 2 ), shape );

	}

	if ( special && item.owner >= 0 && item.owner < tree.names.count ( ) )
		text.add ( tree.names [ static_cast < size_t > ( item.owner ) ].get ( ) );
	else
		text.add ( name.text ( ) );

	const wchar_t* at = shape.text ( );

	if ( item.method ) {

		text.add ( L"(" );

		if ( *at == L'(' ) {

			at++;

			for ( int32_t i = 0; *at && *at != L')' && i < 256 && text.size ( ) < 400; i++ ) {

				if ( i )
					text.add ( L", " );

				if ( !classtree_descriptor ( at, text ) )
					break;

			}

			while ( *at && *at != L')' )
				at++;

			if ( *at == L')' )
				at++;

		}

		text.add ( L")" );

		if ( !special && *at ) {

			text.add ( L" : " );
			classtree_descriptor ( at, text );

		}

	} else if ( *at ) {

		text.add ( L" : " );
		classtree_descriptor ( at, text );

	}

	classtree_put_access ( item.access, item.method, side );

}

bool ui::app::classtree_active ( ) const {

	return file.loaded ( ) && ( ( file.java && file.arch == loader::machine::JVM ) || ( file.dex && file.arch == loader::machine::DALVIK ) );

}

const void* ui::app::classtree_source ( ) const {

	if ( !classtree_active ( ) )
		return nullptr;

	return file.java ? static_cast < const void* > ( file.java ) : static_cast < const void* > ( file.dex );

}

void ui::app::index_classtree ( ) {

	manifold = manifold_state ( );

	manifold_state& tree = manifold;
	classtree_state& bytes = tree.bytecode;

	if ( file.java )
		classtree_read_jvm ( bytes, *file.java, file.base );
	else if ( file.dex )
		classtree_read_dex ( bytes, *file.dex );

	classtree_nest ( bytes );

	int32_t types = bytes.types.count ( );
	base::list < int32_t > tops;

	tree.open_types.fill ( static_cast < size_t > ( types ), 0 );

	for ( int32_t t = 0; t < types; t++ ) {

		if ( bytes.types [ static_cast < size_t > ( t ) ].outer < 0 )
			tops.push ( t );

	}

	base::sort ( tops.data ( ), tops.count ( ), [ & ] ( int32_t a, int32_t b ) {

		int32_t order = base::compare_folded ( bytes.packages [ static_cast < size_t > ( a ) ].get ( ), bytes.packages [ static_cast < size_t > ( b ) ].get ( ) );

		if ( order )
			return order < 0;

		return base::compare_folded ( bytes.names [ static_cast < size_t > ( a ) ].get ( ), bytes.names [ static_cast < size_t > ( b ) ].get ( ) ) < 0;

	} );

	const wchar_t* last = nullptr;

	for ( int32_t t : tops ) {

		const wchar_t* space = bytes.packages [ static_cast < size_t > ( t ) ].get ( );

		if ( !last || !base::same_text ( last, space ) ) {

			tree.spaces.push ( base::text ( space ) );
			tree.space_start.push ( tree.space_types.count ( ) );
			last = space;

		}

		tree.space_types.push ( t );

	}

	tree.space_start.push ( tree.space_types.count ( ) );
	tree.open_spaces.fill ( static_cast < size_t > ( tree.spaces.count ( ) ), tree.spaces.count ( ) == 1 ? 1 : 0 );

	base::list < int32_t > counts;

	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ ) {

		int32_t outer = bytes.types [ static_cast < size_t > ( t ) ].outer;

		if ( outer >= 0 )
			counts [ static_cast < size_t > ( outer ) ]++;

	}

	tree.child_start.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ )
		tree.child_start [ static_cast < size_t > ( t + 1 ) ] = tree.child_start [ static_cast < size_t > ( t ) ] + counts [ static_cast < size_t > ( t ) ];

	tree.children.fill ( static_cast < size_t > ( tree.child_start [ static_cast < size_t > ( types ) ] ), 0 );
	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ ) {

		int32_t outer = bytes.types [ static_cast < size_t > ( t ) ].outer;

		if ( outer >= 0 )
			tree.children [ static_cast < size_t > ( tree.child_start [ static_cast < size_t > ( outer ) ] + counts [ static_cast < size_t > ( outer ) ]++ ) ] = t;

	}

	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( const classtree_member& item : bytes.members )
		counts [ static_cast < size_t > ( item.owner ) ]++;

	tree.member_start.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ )
		tree.member_start [ static_cast < size_t > ( t + 1 ) ] = tree.member_start [ static_cast < size_t > ( t ) ] + counts [ static_cast < size_t > ( t ) ];

	tree.members.fill ( static_cast < size_t > ( tree.member_start [ static_cast < size_t > ( types ) ] ), 0 );
	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t i = 0; i < bytes.members.count ( ); i++ ) {

		int32_t owner = bytes.members [ static_cast < size_t > ( i ) ].owner;

		tree.members [ static_cast < size_t > ( tree.member_start [ static_cast < size_t > ( owner ) ] + counts [ static_cast < size_t > ( owner ) ]++ ) ] = i;

	}

}

bool ui::app::classtree_member_matches ( int32_t member, const wchar_t* needle ) {

	base::writer text;

	classtree_member_name ( manifold.bytecode, manifold.bytecode.members [ static_cast < size_t > ( member ) ], text );

	return base::contains_folded ( text.text ( ), needle );

}

bool ui::app::classtree_type_matches ( int32_t type, const wchar_t* needle, int32_t depth ) {

	if ( base::contains_folded ( manifold.bytecode.names [ static_cast < size_t > ( type ) ].get ( ), needle ) )
		return true;

	for ( int32_t k = manifold.member_start [ static_cast < size_t > ( type ) ]; k < manifold.member_start [ static_cast < size_t > ( type + 1 ) ]; k++ ) {

		if ( classtree_member_matches ( manifold.members [ static_cast < size_t > ( k ) ], needle ) )
			return true;

	}

	for ( int32_t k = manifold.child_start [ static_cast < size_t > ( type ) ]; k < manifold.child_start [ static_cast < size_t > ( type + 1 ) ] && depth < 16; k++ ) {

		if ( classtree_type_matches ( manifold.children [ static_cast < size_t > ( k ) ], needle, depth + 1 ) )
			return true;

	}

	return false;

}

void ui::app::push_classtree_type ( int32_t type, int32_t depth, const wchar_t* needle ) {

	bool filtered = needle [ 0 ] != 0;
	manifold_row row;

	if ( depth > 24 || ( filtered && !classtree_type_matches ( type, needle, 0 ) ) )
		return;

	bool itself = filtered && base::contains_folded ( manifold.bytecode.names [ static_cast < size_t > ( type ) ].get ( ), needle );
	bool open = manifold.open_types [ static_cast < size_t > ( type ) ] != 0;

	row.kind = manifold_kind::TYPE;
	row.index = type;
	row.depth = depth;
	manifold.rows.push ( row );

	if ( ( !filtered || itself ) && !open )
		return;

	const wchar_t* inner = itself ? L"" : needle;

	for ( int32_t k = manifold.child_start [ static_cast < size_t > ( type ) ]; k < manifold.child_start [ static_cast < size_t > ( type + 1 ) ]; k++ )
		push_classtree_type ( manifold.children [ static_cast < size_t > ( k ) ], depth + 1, inner );

	for ( int32_t k = manifold.member_start [ static_cast < size_t > ( type ) ]; k < manifold.member_start [ static_cast < size_t > ( type + 1 ) ]; k++ ) {

		int32_t member = manifold.members [ static_cast < size_t > ( k ) ];

		if ( inner [ 0 ] && !classtree_member_matches ( member, inner ) )
			continue;

		manifold_row item;

		item.kind = manifold.bytecode.members [ static_cast < size_t > ( member ) ].method ? manifold_kind::ROUTINE : manifold_kind::FIELD;
		item.index = member;
		item.depth = depth + 1;
		manifold.rows.push ( item );

	}

}

void ui::app::refresh_classtree ( const wchar_t* needle ) {

	if ( manifold.bytecode.source != classtree_source ( ) )
		index_classtree ( );

	manifold_state& tree = manifold;
	bool filtered = needle [ 0 ] != 0;
	manifold_row root;

	tree.rows.clear ( );
	root.kind = manifold_kind::ASSEMBLY;
	tree.rows.push ( root );

	if ( tree.root_open || filtered ) {

		for ( int32_t s = 0; s < tree.spaces.count ( ); s++ ) {

			int32_t first = tree.space_start [ static_cast < size_t > ( s ) ];
			int32_t end = tree.space_start [ static_cast < size_t > ( s + 1 ) ];
			bool any = !filtered;

			for ( int32_t k = first; k < end && !any; k++ )
				any = classtree_type_matches ( tree.space_types [ static_cast < size_t > ( k ) ], needle, 0 );

			if ( !any )
				continue;

			manifold_row row;

			row.kind = manifold_kind::SPACE;
			row.index = s;
			row.depth = 1;
			tree.rows.push ( row );

			if ( !filtered && !tree.open_spaces [ static_cast < size_t > ( s ) ] )
				continue;

			for ( int32_t k = first; k < end; k++ )
				push_classtree_type ( tree.space_types [ static_cast < size_t > ( k ) ], 2, needle );

		}

	}

	tree.labels.clear ( );
	tree.sides.clear ( );
	tree.labeled.fill ( static_cast < size_t > ( tree.rows.count ( ) ), 0 );
	tree.labels.resize ( static_cast < size_t > ( tree.rows.count ( ) ) );
	tree.sides.resize ( static_cast < size_t > ( tree.rows.count ( ) ) );

}

void ui::app::classtree_label ( const manifold_row& row, base::writer& text, base::writer& side ) {

	const classtree_state& bytes = manifold.bytecode;

	switch ( row.kind ) {

		case manifold_kind::ASSEMBLY: {

			text.add ( file.name.get ( ) );

			if ( bytes.dex && file.dex && !file.dex->parts.empty ( ) ) {

				uint32_t version = file.dex->parts [ 0 ].version;

				if ( file.dex->parts.count ( ) > 1 )
					side.number ( file.dex->parts.count ( ) ).add ( L" dex files" );
				else
					side.add ( L"dex " ).add ( version < 100 ? L"0" : L"" ).add ( version < 10 ? L"0" : L"" ).number ( version );

			} else if ( !bytes.dex && file.java && !file.java->classes.empty ( ) ) {

				uint16_t major = file.java->classes [ 0 ].major;

				if ( file.type == loader::format::JAVA_ARCHIVE )
					side.add ( L"jar" );
				else
					side.add ( L"Java " ).number ( major >= 49 ? major - 44 : 1 );

			}

			return;

		}

		case manifold_kind::SPACE: {

			const wchar_t* name = manifold.spaces [ static_cast < size_t > ( row.index ) ].get ( );

			text.add ( name [ 0 ] ? name : L"-" );
			side.number ( manifold.space_start [ static_cast < size_t > ( row.index + 1 ) ] - manifold.space_start [ static_cast < size_t > ( row.index ) ] );

			return;

		}

		case manifold_kind::TYPE:
			text.add ( bytes.names [ static_cast < size_t > ( row.index ) ].get ( ) );
			classtree_class_side ( bytes.types [ static_cast < size_t > ( row.index ) ].access, side );
			return;

		default:
			classtree_member_text ( bytes, bytes.members [ static_cast < size_t > ( row.index ) ], text, side );
			return;

	}

}

void ui::app::click_classtree ( const manifold_row& row ) {

	switch ( row.kind ) {

		case manifold_kind::ASSEMBLY:
			manifold.root_open = !manifold.root_open;
			refresh_filter ( panel::CLASSES );
			return;

		case manifold_kind::SPACE:
			manifold.open_spaces [ static_cast < size_t > ( row.index ) ] = manifold.open_spaces [ static_cast < size_t > ( row.index ) ] ? 0 : 1;
			refresh_filter ( panel::CLASSES );
			return;

		case manifold_kind::TYPE:
			manifold.open_types [ static_cast < size_t > ( row.index ) ] = manifold.open_types [ static_cast < size_t > ( row.index ) ] ? 0 : 1;
			go ( manifold.bytecode.types [ static_cast < size_t > ( row.index ) ].code, true );
			refresh_filter ( panel::CLASSES );
			return;

		default:
			go ( manifold.bytecode.members [ static_cast < size_t > ( row.index ) ].code, true );
			return;

	}

}
