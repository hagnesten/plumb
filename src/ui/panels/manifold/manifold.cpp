#include "ui/panels/manifold/manifold.h"
#include "ui/core/app/app.h"
#include "ui/style/icons/icons.h"
#include "decompiler/managed/types/types.h"
#include "decompiler/managed/headers/headers.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/entry/entry.h"
#include "loader/clr/names/names.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

const wchar_t* const ui::manifold_shapes [ 5 ] = { L"class", L"struct", L"interface", L"enum", L"delegate" };

bool ui::app::manifold_active ( ) const {

	return file.loaded ( ) && ( ( file.dotnet && !file.dotnet->types.empty ( ) ) || classtree_active ( ) );

}

bool ui::app::manifold_hidden_type ( int32_t type ) const {

	if ( manifold_generated || !file.dotnet || type < 0 || type >= file.dotnet->types.count ( ) )
		return false;

	const char* name = file.dotnet->string ( file.dotnet->types [ static_cast < size_t > ( type ) ].name );

	return name [ 0 ] == '<' && !decompiler::managed::same_text_utf8 ( name, "<Module>" );

}

bool ui::app::manifold_hidden_member ( int32_t member ) const {

	if ( manifold_generated || !file.dotnet )
		return false;

	const loader::clr::model& source = *file.dotnet;
	manifold_kind kind = static_cast < manifold_kind > ( member >> 28 );
	int32_t index = member & 0x0FFFFFFF;
	const char* name = "";

	if ( kind == manifold_kind::FIELD )
		name = source.string ( source.fields [ static_cast < size_t > ( index ) ].name );
	else if ( kind == manifold_kind::METHOD )
		name = source.string ( source.methods [ static_cast < size_t > ( index ) ].name );

	return name [ 0 ] == '<';

}

bool ui::app::manifold_expandable ( const manifold_row& row ) const {

	if ( row.kind == manifold_kind::ASSEMBLY || row.kind == manifold_kind::SPACE )
		return true;

	if ( row.kind != manifold_kind::TYPE )
		return false;

	return manifold.member_start [ static_cast < size_t > ( row.index + 1 ) ] > manifold.member_start [ static_cast < size_t > ( row.index ) ] || manifold.child_start [ static_cast < size_t > ( row.index + 1 ) ] > manifold.child_start [ static_cast < size_t > ( row.index ) ];

}

bool ui::app::manifold_open ( const manifold_row& row ) const {

	if ( row.kind == manifold_kind::ASSEMBLY )
		return manifold.root_open;

	if ( row.kind == manifold_kind::SPACE )
		return manifold.open_spaces [ static_cast < size_t > ( row.index ) ] != 0;

	return row.kind == manifold_kind::TYPE && manifold.open_types [ static_cast < size_t > ( row.index ) ] != 0;

}

void ui::app::manifold_set_open ( const manifold_row& row, bool open ) {

	if ( row.kind == manifold_kind::ASSEMBLY )
		manifold.root_open = open;
	else if ( row.kind == manifold_kind::SPACE )
		manifold.open_spaces [ static_cast < size_t > ( row.index ) ] = open ? 1 : 0;
	else if ( row.kind == manifold_kind::TYPE )
		manifold.open_types [ static_cast < size_t > ( row.index ) ] = open ? 1 : 0;

	refresh_filter ( panel::CLASSES );

}

void ui::app::manifold_reveal ( int32_t pick ) {

	int32_t slot = static_cast < int32_t > ( panel::CLASSES );
	scroller& scroll = browser_scroll [ slot ];
	float row_h = metric::list_row;
	float top = static_cast < float > ( pick ) * row_h;

	if ( manifold_view_h <= row_h )
		return;

	if ( top < scroll.target )
		scroll.target = top;
	else if ( top + row_h + 4.0f > scroll.target + manifold_view_h )
		scroll.target = top + row_h + 4.0f - manifold_view_h;

}

bool ui::app::manifold_key ( uint32_t code ) {

	int32_t slot = static_cast < int32_t > ( panel::CLASSES );
	base::list < int32_t >& order = shown [ slot ];
	int32_t count = order.count ( );
	int32_t pick = browser_pick [ slot ];
	int32_t page = base::max ( static_cast < int32_t > ( manifold_view_h / metric::list_row ) - 1, 1 );

	if ( !count )
		return false;

	if ( pick < 0 || pick >= count )
		pick = -1;

	switch ( code ) {

		case keys::DOWN:
			pick = base::min ( pick + 1, count - 1 );
			break;

		case keys::UP:
			pick = base::max ( pick - 1, 0 );
			break;

		case keys::HOME:
			pick = 0;
			break;

		case keys::END:
			pick = count - 1;
			break;

		case keys::NEXT:
			pick = base::min ( base::max ( pick, 0 ) + page, count - 1 );
			break;

		case keys::PRIOR:
			pick = base::max ( pick - page, 0 );
			break;

		case keys::RIGHT:
		case keys::LEFT:
		case keys::RETURN: {

			if ( pick < 0 )
				return true;

			int32_t value = order [ static_cast < size_t > ( pick ) ];

			if ( value < 0 || value >= manifold.rows.count ( ) )
				return true;

			manifold_row row = manifold.rows [ static_cast < size_t > ( value ) ];

			if ( code == keys::RETURN || !file.dotnet ) {

				click_manifold ( row );
				browser_pick [ slot ] = pick;
				manifold_reveal ( pick );

				return true;

			}

			if ( code == keys::RIGHT ) {

				if ( manifold_expandable ( row ) && !manifold_open ( row ) && !filters [ slot ].length )
					manifold_set_open ( row, true );
				else if ( pick + 1 < shown [ slot ].count ( ) )
					pick++;

			} else {

				if ( manifold_expandable ( row ) && manifold_open ( row ) && !filters [ slot ].length )
					manifold_set_open ( row, false );
				else {

					for ( int32_t k = pick - 1; k >= 0; k-- ) {

						int32_t other = shown [ slot ] [ static_cast < size_t > ( k ) ];

						if ( other >= 0 && other < manifold.rows.count ( ) && manifold.rows [ static_cast < size_t > ( other ) ].depth < row.depth ) {

							pick = k;

							break;

						}

					}

				}

			}

			break;

		}

		default:
			return false;

	}

	browser_pick [ slot ] = pick;
	manifold_reveal ( pick );

	return true;

}

void ui::app::index_manifold ( ) {

	const loader::clr::model& source = *file.dotnet;
	manifold_state& tree = manifold;
	int32_t types = source.types.count ( );

	tree = manifold_state ( );
	tree.source = file.dotnet;
	tree.open_types.fill ( static_cast < size_t > ( types ), 0 );
	tree.accessors.fill ( static_cast < size_t > ( source.methods.count ( ) ), 0 );

	for ( const loader::clr::property_info& item : source.properties ) {

		if ( item.getter >= 0 )
			tree.accessors [ static_cast < size_t > ( item.getter ) ] = 1;

		if ( item.setter >= 0 )
			tree.accessors [ static_cast < size_t > ( item.setter ) ] = 1;

	}

	for ( const loader::clr::event_info& item : source.events ) {

		if ( item.adder >= 0 )
			tree.accessors [ static_cast < size_t > ( item.adder ) ] = 1;

		if ( item.remover >= 0 )
			tree.accessors [ static_cast < size_t > ( item.remover ) ] = 1;

	}

	auto folded_less = [ ] ( const char* a, const char* b ) {

		for ( ; *a && *b; a++, b++ ) {

			char x = *a >= 'A' && *a <= 'Z' ? static_cast < char > ( *a + 32 ) : *a;
			char y = *b >= 'A' && *b <= 'Z' ? static_cast < char > ( *b + 32 ) : *b;

			if ( x != y )
				return x < y;

		}

		return *a == 0 && *b != 0;

	};

	base::list < int32_t > tops;
	base::list < int32_t > space_of;

	space_of.fill ( static_cast < size_t > ( types ), -1 );

	for ( int32_t t = 0; t < types; t++ ) {

		if ( source.types [ static_cast < size_t > ( t ) ].enclosing < 0 )
			tops.push ( t );

	}

	base::sort ( tops.data ( ), tops.count ( ), [ & ] ( int32_t a, int32_t b ) {

		const loader::clr::type_info& left = source.types [ static_cast < size_t > ( a ) ];
		const loader::clr::type_info& right = source.types [ static_cast < size_t > ( b ) ];
		const char* left_space = source.string ( left.space );
		const char* right_space = source.string ( right.space );

		if ( folded_less ( left_space, right_space ) )
			return true;

		if ( folded_less ( right_space, left_space ) )
			return false;

		return folded_less ( source.string ( left.name ), source.string ( right.name ) );

	} );

	const char* last = nullptr;

	for ( int32_t t : tops ) {

		const char* space = source.string ( source.types [ static_cast < size_t > ( t ) ].space );

		if ( !last || !decompiler::managed::same_text_utf8 ( last, space ) ) {

			base::writer name;

			loader::clr::put_utf8 ( name, space );
			tree.spaces.push ( base::text ( name.text ( ) ) );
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

		int32_t outer = source.types [ static_cast < size_t > ( t ) ].enclosing;

		if ( outer >= 0 )
			counts [ static_cast < size_t > ( outer ) ]++;

	}

	tree.child_start.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ )
		tree.child_start [ static_cast < size_t > ( t + 1 ) ] = tree.child_start [ static_cast < size_t > ( t ) ] + counts [ static_cast < size_t > ( t ) ];

	tree.children.fill ( static_cast < size_t > ( tree.child_start [ static_cast < size_t > ( types ) ] ), 0 );
	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ ) {

		int32_t outer = source.types [ static_cast < size_t > ( t ) ].enclosing;

		if ( outer >= 0 )
			tree.children [ static_cast < size_t > ( tree.child_start [ static_cast < size_t > ( outer ) ] + counts [ static_cast < size_t > ( outer ) ]++ ) ] = t;

	}

	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	auto each_member = [ & ] ( auto&& visit ) {

		for ( int32_t i = 0; i < source.fields.count ( ); i++ )
			visit ( source.fields [ static_cast < size_t > ( i ) ].owner, ( static_cast < int32_t > ( manifold_kind::FIELD ) << 28 ) | i );

		for ( int32_t i = 0; i < source.properties.count ( ); i++ )
			visit ( source.properties [ static_cast < size_t > ( i ) ].owner, ( static_cast < int32_t > ( manifold_kind::PROPERTY ) << 28 ) | i );

		for ( int32_t i = 0; i < source.events.count ( ); i++ )
			visit ( source.events [ static_cast < size_t > ( i ) ].owner, ( static_cast < int32_t > ( manifold_kind::EVENT ) << 28 ) | i );

		for ( int32_t i = 0; i < source.methods.count ( ); i++ ) {

			if ( !tree.accessors [ static_cast < size_t > ( i ) ] )
				visit ( source.methods [ static_cast < size_t > ( i ) ].owner, ( static_cast < int32_t > ( manifold_kind::METHOD ) << 28 ) | i );

		}

	};

	each_member ( [ & ] ( int32_t owner, int32_t ) {

		if ( owner >= 0 && owner < types )
			counts [ static_cast < size_t > ( owner ) ]++;

	} );

	tree.member_start.fill ( static_cast < size_t > ( types + 1 ), 0 );

	for ( int32_t t = 0; t < types; t++ )
		tree.member_start [ static_cast < size_t > ( t + 1 ) ] = tree.member_start [ static_cast < size_t > ( t ) ] + counts [ static_cast < size_t > ( t ) ];

	tree.members.fill ( static_cast < size_t > ( tree.member_start [ static_cast < size_t > ( types ) ] ), 0 );
	counts.fill ( static_cast < size_t > ( types + 1 ), 0 );

	each_member ( [ & ] ( int32_t owner, int32_t code ) {

		if ( owner >= 0 && owner < types )
			tree.members [ static_cast < size_t > ( tree.member_start [ static_cast < size_t > ( owner ) ] + counts [ static_cast < size_t > ( owner ) ]++ ) ] = code;

	} );

}

bool ui::app::manifold_member_matches ( int32_t member, const wchar_t* needle ) {

	const loader::clr::model& source = *file.dotnet;
	manifold_kind kind = static_cast < manifold_kind > ( member >> 28 );
	int32_t index = member & 0x0FFFFFFF;
	const char* name = "";
	base::writer text;

	switch ( kind ) {

		case manifold_kind::FIELD:
			name = source.string ( source.fields [ static_cast < size_t > ( index ) ].name );
			break;

		case manifold_kind::PROPERTY:
			name = source.string ( source.properties [ static_cast < size_t > ( index ) ].name );
			break;

		case manifold_kind::EVENT:
			name = source.string ( source.events [ static_cast < size_t > ( index ) ].name );
			break;

		default:
			name = source.string ( source.methods [ static_cast < size_t > ( index ) ].name );
			break;

	}

	loader::clr::put_utf8 ( text, name );

	return base::contains_folded ( text.text ( ), needle );

}

bool ui::app::manifold_type_matches ( int32_t type, const wchar_t* needle, int32_t depth ) {

	const loader::clr::model& source = *file.dotnet;
	base::writer text;

	loader::clr::put_utf8 ( text, source.string ( source.types [ static_cast < size_t > ( type ) ].name ) );

	if ( base::contains_folded ( text.text ( ), needle ) )
		return true;

	for ( int32_t k = manifold.member_start [ static_cast < size_t > ( type ) ]; k < manifold.member_start [ static_cast < size_t > ( type + 1 ) ]; k++ ) {

		if ( manifold_member_matches ( manifold.members [ static_cast < size_t > ( k ) ], needle ) )
			return true;

	}

	for ( int32_t k = manifold.child_start [ static_cast < size_t > ( type ) ]; k < manifold.child_start [ static_cast < size_t > ( type + 1 ) ] && depth < 16; k++ ) {

		if ( manifold_type_matches ( manifold.children [ static_cast < size_t > ( k ) ], needle, depth + 1 ) )
			return true;

	}

	return false;

}

void ui::app::push_manifold_type ( int32_t type, int32_t depth, const wchar_t* needle ) {

	const loader::clr::model& source = *file.dotnet;
	bool filtered = needle [ 0 ] != 0;
	base::writer text;
	manifold_row row;

	if ( depth > 24 || manifold_hidden_type ( type ) || ( filtered && !manifold_type_matches ( type, needle, 0 ) ) )
		return;

	loader::clr::put_utf8 ( text, source.string ( source.types [ static_cast < size_t > ( type ) ].name ) );

	bool itself = filtered && base::contains_folded ( text.text ( ), needle );
	bool open = manifold.open_types [ static_cast < size_t > ( type ) ] != 0;

	row.kind = manifold_kind::TYPE;
	row.index = type;
	row.depth = depth;
	manifold.rows.push ( row );

	if ( ( !filtered || itself ) && !open )
		return;

	const wchar_t* inner = itself ? L"" : needle;

	for ( int32_t k = manifold.child_start [ static_cast < size_t > ( type ) ]; k < manifold.child_start [ static_cast < size_t > ( type + 1 ) ]; k++ )
		push_manifold_type ( manifold.children [ static_cast < size_t > ( k ) ], depth + 1, inner );

	for ( int32_t k = manifold.member_start [ static_cast < size_t > ( type ) ]; k < manifold.member_start [ static_cast < size_t > ( type + 1 ) ]; k++ ) {

		int32_t member = manifold.members [ static_cast < size_t > ( k ) ];

		if ( manifold_hidden_member ( member ) || ( inner [ 0 ] && !manifold_member_matches ( member, inner ) ) )
			continue;

		manifold_row item;

		item.kind = static_cast < manifold_kind > ( member >> 28 );
		item.index = member & 0x0FFFFFFF;
		item.depth = depth + 1;
		manifold.rows.push ( item );

	}

}

void ui::app::refresh_manifold ( const wchar_t* needle ) {

	if ( !manifold_active ( ) )
		return;

	if ( !file.dotnet ) {

		refresh_classtree ( needle );

		return;

	}

	if ( manifold.source != file.dotnet )
		index_manifold ( );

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
				any = manifold_type_matches ( tree.space_types [ static_cast < size_t > ( k ) ], needle, 0 ) && !manifold_hidden_type ( tree.space_types [ static_cast < size_t > ( k ) ] );

			bool visible = false;

			for ( int32_t k = first; k < end && !visible; k++ )
				visible = !manifold_hidden_type ( tree.space_types [ static_cast < size_t > ( k ) ] );

			if ( !visible )
				continue;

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
				push_manifold_type ( tree.space_types [ static_cast < size_t > ( k ) ], 2, needle );

		}

	}

	tree.labels.clear ( );
	tree.sides.clear ( );
	tree.labeled.fill ( static_cast < size_t > ( tree.rows.count ( ) ), 0 );
	tree.labels.resize ( static_cast < size_t > ( tree.rows.count ( ) ) );
	tree.sides.resize ( static_cast < size_t > ( tree.rows.count ( ) ) );

}

void ui::app::manifold_label ( const manifold_row& row, base::writer& text, base::writer& side ) {

	if ( !file.dotnet ) {

		classtree_label ( row, text, side );

		return;

	}

	const loader::clr::model& source = *file.dotnet;
	decompiler::managed::method_state view;

	view.source = &source;
	view.file = &file;

	switch ( row.kind ) {

		case manifold_kind::ASSEMBLY: {

			if ( source.rows ( loader::clr::table::ASSEMBLY ) ) {

				loader::clr::put_utf8 ( text, source.string ( source.cell ( loader::clr::table::ASSEMBLY, 1, 7 ) ) );
				side.number ( source.cell ( loader::clr::table::ASSEMBLY, 1, 1 ) ).add ( L"." ).number ( source.cell ( loader::clr::table::ASSEMBLY, 1, 2 ) ).add ( L"." ).number ( source.cell ( loader::clr::table::ASSEMBLY, 1, 3 ) ).add ( L"." ).number ( source.cell ( loader::clr::table::ASSEMBLY, 1, 4 ) );

			} else
				text.add ( file.name.get ( ) );

			return;

		}

		case manifold_kind::SPACE: {

			const wchar_t* name = manifold.spaces [ static_cast < size_t > ( row.index ) ].get ( );

			text.add ( name [ 0 ] ? name : L"-" );
			side.number ( manifold.space_start [ static_cast < size_t > ( row.index + 1 ) ] - manifold.space_start [ static_cast < size_t > ( row.index ) ] );

			return;

		}

		case manifold_kind::TYPE: {

			decompiler::managed::put_trimmed ( text, source.string ( source.types [ static_cast < size_t > ( row.index ) ].name ) );
			decompiler::managed::declared_generics ( source, 0x02000000u | static_cast < uint32_t > ( row.index + 1 ), decompiler::managed::inherited_generics ( source, row.index ), text );
			side.add ( manifold_shapes [ static_cast < int32_t > ( decompiler::managed::shape_of_type ( source, row.index ) ) ] );

			return;

		}

		case manifold_kind::FIELD: {

			const loader::clr::field_info& item = source.fields [ static_cast < size_t > ( row.index ) ];
			decompiler::managed::sig_type type;

			view.owner = item.owner;
			loader::clr::put_utf8 ( text, source.string ( item.name ) );
			text.add ( L" : " );

			if ( decompiler::managed::field_type ( view, item.signature, -1, type ) )
				decompiler::managed::type_text ( view, type, text );

			if ( item.flags & 0x40 )
				side.add ( L"const" );
			else if ( item.flags & 0x10 )
				side.add ( L"static" );

			return;

		}

		case manifold_kind::PROPERTY: {

			const loader::clr::property_info& item = source.properties [ static_cast < size_t > ( row.index ) ];
			decompiler::managed::method_shape shape;
			const uint8_t* at = nullptr;
			uint32_t length = 0;

			view.owner = item.owner;
			loader::clr::put_utf8 ( text, source.string ( item.name ) );

			if ( source.blob ( item.signature, at, length ) && length && decompiler::managed::read_shape_at ( view, at, at + length, -1, shape ) ) {

				text.add ( L" : " );
				decompiler::managed::type_text ( view, shape.result, text );

			}

			side.add ( item.getter >= 0 && item.setter >= 0 ? L"get set" : ( item.getter >= 0 ? L"get" : L"set" ) );

			return;

		}

		case manifold_kind::EVENT: {

			const loader::clr::event_info& item = source.events [ static_cast < size_t > ( row.index ) ];

			view.owner = item.owner;
			loader::clr::put_utf8 ( text, source.string ( item.name ) );

			if ( item.type ) {

				text.add ( L" : " );
				decompiler::managed::token_text ( view, item.type, -1, text, false );

			}

			side.add ( L"event" );

			return;

		}

		default: {

			const loader::clr::method_info& item = source.methods [ static_cast < size_t > ( row.index ) ];
			const char* name = source.string ( item.name );
			bool constructor = decompiler::managed::same_text_utf8 ( name, ".ctor" ) || decompiler::managed::same_text_utf8 ( name, ".cctor" );

			decompiler::managed::prepare_method ( view, source, file, row.index );

			if ( constructor && item.owner >= 0 )
				decompiler::managed::put_trimmed ( text, source.string ( source.types [ static_cast < size_t > ( item.owner ) ].name ) );
			else
				loader::clr::put_utf8 ( text, name );

			decompiler::managed::declared_generics ( source, 0x06000000u | static_cast < uint32_t > ( row.index + 1 ), 0, text );
			text.add ( L"(" );

			for ( int32_t i = 0; i < view.params.count ( ) && text.size ( ) < 400; i++ ) {

				if ( i )
					text.add ( L", " );

				decompiler::managed::type_text ( view, view.params [ static_cast < size_t > ( i ) ], text );

			}

			text.add ( L")" );

			if ( !constructor ) {

				text.add ( L" : " );
				decompiler::managed::type_text ( view, view.result, text );

			}

			if ( item.body )
				side.hex ( item.code, file.wide ( ) ? 9 : 8 );
			else
				side.add ( ( item.flags & 0x400 ) ? L"abstract" : L"extern" );

			return;

		}

	}

}

void ui::app::open_type_code ( int32_t type ) {

	if ( type >= 0 )
		open_managed_code ( decompiler::managed::type_key ( type ) );

}

void ui::app::open_managed_code ( uint64_t key ) {

	if ( !db || !analysis_applied )
		return;

	pane& item = panes [ focused_pane ];

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( documents [ item.tabs [ i ] ].kind == view::PSEUDOCODE && documents [ item.tabs [ i ] ].state.function == key ) {

			focus_document ( focused_pane, i );

			return;

		}

	}

	if ( showing == view::PSEUDOCODE ) {

		now->back_stack.push ( now->function );
		now->forward_stack.clear ( );
		now->function = key;
		now->code_scroll = scroller ( );
		now->code_line = 0;
		now->code_col = 0;
		now->code_ranged = false;
		now->code_ready = false;

		return;

	}

	int32_t slot = open_document ( view::PSEUDOCODE, focused_pane, now ? now->cursor_address : 0 );

	if ( slot >= 0 )
		documents [ slot ].state.function = key;

}

void ui::app::click_manifold ( const manifold_row& row ) {

	if ( !file.dotnet ) {

		click_classtree ( row );

		return;

	}

	const loader::clr::model& source = *file.dotnet;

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
			open_type_code ( row.index );
			refresh_filter ( panel::CLASSES );
			return;

		case manifold_kind::FIELD:
			open_type_code ( source.fields [ static_cast < size_t > ( row.index ) ].owner );
			return;

		case manifold_kind::PROPERTY:
		case manifold_kind::EVENT: {

			int32_t method = row.kind == manifold_kind::PROPERTY ? ( source.properties [ static_cast < size_t > ( row.index ) ].getter >= 0 ? source.properties [ static_cast < size_t > ( row.index ) ].getter : source.properties [ static_cast < size_t > ( row.index ) ].setter ) : source.events [ static_cast < size_t > ( row.index ) ].adder;
			int32_t owner = row.kind == manifold_kind::PROPERTY ? source.properties [ static_cast < size_t > ( row.index ) ].owner : source.events [ static_cast < size_t > ( row.index ) ].owner;

			if ( method >= 0 && source.methods [ static_cast < size_t > ( method ) ].body )
				go ( source.methods [ static_cast < size_t > ( method ) ].code, true );
			else
				open_type_code ( owner );

			return;

		}

		default:

			if ( source.methods [ static_cast < size_t > ( row.index ) ].body && file.arch != loader::machine::CIL )
				open_managed_code ( source.methods [ static_cast < size_t > ( row.index ) ].code );
			else if ( source.methods [ static_cast < size_t > ( row.index ) ].body )
				go ( source.methods [ static_cast < size_t > ( row.index ) ].code, true );
			else
				open_type_code ( source.methods [ static_cast < size_t > ( row.index ) ].owner );

			return;

	}

}

void ui::app::draw_manifold ( math::rect area, float inner_w ) {

	render::canvas& c = canvas;
	int32_t slot = static_cast < int32_t > ( panel::CLASSES );
	float x = area.right ( ) - inner_w;
	base::writer count;

	if ( filters [ slot ].revision != filter_seen [ slot ] || manifold.source != file.dotnet || manifold.bytecode.source != classtree_source ( ) )
		refresh_filter ( panel::CLASSES );

	int32_t types = file.dotnet ? file.dotnet->types.count ( ) : manifold.bytecode.types.count ( );
	float side_room = file.dotnet ? 90.0f : base::min ( 150.0f, inner_w * 0.4f );

	count.grouped ( static_cast < uint64_t > ( types ) ).add ( types == 1 ? L" type" : L" types" );

	math::rect header ( x + 10.0f, area.y, inner_w - 20.0f, metric::header );

	float count_right = header.right ( );

	if ( file.dotnet ) {

		if ( icon_button ( make_id ( "manifold_generated" ), math::vec2 ( header.right ( ) - 9.0f, header.center ( ).y ), 20.0f, icons::FILTER, 11.0f, manifold_generated ? L"Hide compiler-generated members" : L"Show compiler-generated members" ) ) {

			manifold_generated = !manifold_generated;
			refresh_filter ( panel::CLASSES );

		}

		if ( manifold_generated )
			c.fill ( math::rect ( header.right ( ) - 15.0f, header.center ( ).y + 8.0f, 12.0f, 2.0f ), 1.0f, ink ( tone::ACCENT ) );

		count_right -= 24.0f;

	}

	c.text ( L"MANIFOLD", render::font::TINY, math::vec2 ( header.x, header.center ( ).y ), ink ( tone::INK_SOFT ) );
	c.text ( count.text ( ), render::font::SMALL, math::vec2 ( count_right, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	text_field ( make_id ( "filter", slot ), filters [ slot ], math::rect ( x + 6.0f, area.y + metric::header, inner_w - 12.0f, metric::field ), L"Filter types or members", icons::SEARCH, render::font::UI );

	float columns_top = metric::header + metric::field + 6.0f;
	math::rect columns ( x, area.y + columns_top, inner_w, 20.0f );

	c.fill ( columns, 0.0f, ink ( tone::SUNKEN ) );
	c.fill ( math::rect ( x, columns.y, inner_w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( x, columns.bottom ( ) - 1.0f, inner_w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Member", render::font::SMALL, math::vec2 ( x + 10.0f, columns.center ( ).y ), ink ( tone::INK_SOFT ) );
	c.text ( L"Detail", render::font::SMALL, math::vec2 ( x + inner_w - 10.0f, columns.center ( ).y ), ink ( tone::INK_SOFT ), render::align::RIGHT );

	math::rect list ( x, columns.bottom ( ), inner_w, area.bottom ( ) - columns.bottom ( ) );
	base::list < int32_t >& order = shown [ slot ];
	scroller& scroll = browser_scroll [ slot ];
	float row_h = metric::list_row;
	float content = static_cast < float > ( order.count ( ) ) * row_h + 4.0f;
	uint64_t list_id = make_id ( "browser_list", slot );

	scroll_region ( list_id, list );
	scroll.target -= take_wheel ( list_id ) * row_h * 3.0f;
	glide ( scroll, content - list.h );
	manifold_view_h = list.h;

	if ( press_event && !area.contains ( mouse ) )
		manifold_focused = false;

	if ( order.empty ( ) ) {

		c.text ( filters [ slot ].length ? L"No matches." : L"No types in this assembly.", render::font::UI, math::vec2 ( list.x + 10.0f, list.y + 16.0f ), ink ( tone::INK_FAINT ) );

		return;

	}

	int32_t first = base::max ( static_cast < int32_t > ( scroll.shown / row_h ), 0 );
	int32_t last = base::min ( order.count ( ), first + static_cast < int32_t > ( list.h / row_h ) + 2 );
	int32_t clicked_row = -1;
	int32_t clicked_at = -1;

	c.push_clip ( list );

	for ( int32_t i = first; i < last; i++ ) {

		int32_t value = order [ static_cast < size_t > ( i ) ];

		if ( value < 0 || value >= manifold.rows.count ( ) )
			continue;

		const manifold_row& row = manifold.rows [ static_cast < size_t > ( value ) ];
		math::rect line ( list.x + 2.0f, list.y + 2.0f + static_cast < float > ( i ) * row_h - scroll.shown, list.w - 4.0f, row_h );
		uint64_t id = make_id ( "browser_row", static_cast < int64_t > ( slot ) * 0x100000000ll + i );
		widget& item = state ( id );
		float cy = line.center ( ).y;
		float indent = line.x + 8.0f + static_cast < float > ( row.depth ) * 12.0f;
		bool expandable = manifold_expandable ( row );
		bool open = manifold_open ( row );

		if ( filters [ slot ].length && row.kind != manifold_kind::TYPE )
			open = true;

		if ( interact ( id, line, item ) ) {

			clicked_row = value;
			clicked_at = i;

		}

		if ( browser_pick [ slot ] == i ) {

			c.fill ( line, 0.0f, ink ( tone::SELECT ) );

			if ( manifold_focused )
				c.fill ( math::rect ( line.x, line.y, 2.0f, line.h ), 0.0f, ink ( tone::ACCENT ) );

		}

		c.fill ( line, 0.0f, ink ( tone::HOVER ).fade ( item.hover ) );

		if ( !manifold.labeled [ static_cast < size_t > ( value ) ] ) {

			base::writer text;
			base::writer side;

			manifold_label ( row, text, side );
			manifold.labels [ static_cast < size_t > ( value ) ].set ( text.text ( ) );
			manifold.sides [ static_cast < size_t > ( value ) ].set ( side.text ( ) );
			manifold.labeled [ static_cast < size_t > ( value ) ] = 1;

		}

		if ( expandable )
			c.icon ( open ? icons::CHEVRON_DOWN : icons::CHEVRON_RIGHT, math::vec2 ( indent + 3.0f, cy ), 9.0f, ink ( open ? tone::ACCENT : tone::INK_FAINT ) );

		float label_x = indent + 14.0f;
		const wchar_t* side_text = manifold.sides [ static_cast < size_t > ( value ) ].get ( );
		float side_w = side_text [ 0 ] ? base::min ( c.measure ( side_text, row.kind == manifold_kind::METHOD ? render::font::MONO_SMALL : render::font::SMALL ), side_room ) + 12.0f : 0.0f;
		float room = line.right ( ) - label_x - side_w - 8.0f;
		tone color = tone::INK;
		render::font font = render::font::MONO_SMALL;

		switch ( row.kind ) {

			case manifold_kind::ASSEMBLY:
				c.icon ( icons::LIBRARY, math::vec2 ( label_x + 5.0f, cy ), 12.0f, ink ( tone::INK_SOFT ) );
				label_x += 16.0f;
				room -= 16.0f;
				font = render::font::UI_STRONG;
				break;

			case manifold_kind::SPACE:
				font = render::font::UI;
				break;

			case manifold_kind::TYPE:
				color = tone::TYPE;
				break;

			case manifold_kind::FIELD:
				color = tone::GLOBAL;
				break;

			case manifold_kind::PROPERTY:
				color = tone::NAME;
				break;

			case manifold_kind::EVENT:
				color = tone::LABEL;
				break;

			default:
				color = tone::FUNCTION;
				break;

		}

		c.text ( manifold.labels [ static_cast < size_t > ( value ) ].get ( ), font, math::vec2 ( label_x, cy ), ink ( color ), render::align::LEFT, room );

		if ( side_text [ 0 ] )
			c.text ( side_text, row.kind == manifold_kind::METHOD ? render::font::MONO_SMALL : render::font::SMALL, math::vec2 ( line.right ( ) - 8.0f, cy ), ink ( row.kind == manifold_kind::METHOD ? tone::ADDRESS : tone::INK_FAINT ), render::align::RIGHT, side_room );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "browser_bar", slot ), list, scroll, content, list.h );

	if ( clicked_row >= 0 ) {

		manifold_row picked = manifold.rows [ static_cast < size_t > ( clicked_row ) ];

		click_manifold ( picked );
		browser_pick [ slot ] = clicked_at;
		manifold_focused = true;

	}

}
