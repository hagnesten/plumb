#include "plugins/vpk/tools/inspect/inspect.h"
#include "base/strings/strings.h"

void vpk::browser::assets_load_resource ( ) {

	assets_is_resource = assets::read_resource ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_resource );
	assets_block = -1;
	assets_kv3_ready = false;
	assets_kv3 = assets::kv3_document ( );
	assets_kv3_rows.clear ( );
	assets_kv3_depths.clear ( );
	assets_kv3_closed.clear ( );
	assets_kv3_flat.clear ( );
	assets_kv3_lines.clear ( );
	assets_inspect_scroll = scroller ( );
	assets_users.clear ( );
	assets_users_at = -1;
	assets_users_for = -1;

	if ( !assets_is_resource )
		return;

	int32_t chosen = -1;

	for ( int32_t i = 0; i < assets_resource.blocks.count ( ); i++ ) {

		const assets::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];

		if ( !assets::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), block ) )
			continue;

		if ( chosen < 0 || ( block.name [ 0 ] == 'D' && block.name [ 1 ] == 'A' && block.name [ 2 ] == 'T' && block.name [ 3 ] == 'A' ) )
			chosen = i;

	}

	assets_pick_block ( chosen >= 0 ? chosen : 0 );

}

void vpk::browser::assets_pick_block ( int32_t block ) {

	assets_block = block >= 0 && block < assets_resource.blocks.count ( ) ? block : -1;
	assets_kv3_ready = false;
	assets_kv3 = assets::kv3_document ( );
	assets_inspect_scroll = scroller ( );

	if ( assets_block < 0 )
		return;

	const assets::resource_block& chosen = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ];

	assets_kv3_ready = assets::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), chosen ) && assets::parse_kv3 ( assets_bytes.data ( ) + chosen.offset, chosen.size, assets_kv3 );
	assets_kv3_closed.clear ( );

	for ( int32_t i = 0; i < assets_kv3.nodes.count ( ); i++ )
		assets_kv3_closed.push ( 0 );

	for ( int32_t i = 0; assets_kv3_ready && i < assets_kv3.nodes.count ( ); i++ ) {

		const assets::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( i ) ];

		if ( item.kind == assets::kv3_kind::ARRAY && item.count > 16 )
			assets_kv3_closed [ static_cast < size_t > ( i ) ] = 1;

	}

	assets_kv3_refresh ( );

}

void vpk::browser::assets_kv3_collect ( int32_t node, int32_t depth, int32_t slot ) {

	if ( node < 0 || node >= assets_kv3.nodes.count ( ) || depth > assets::kv3_depth_limit )
		return;

	assets_kv3_rows.push ( node );
	assets_kv3_depths.push ( depth );
	assets_kv3_slots.push ( slot );

	if ( assets_kv3_closed [ static_cast < size_t > ( node ) ] )
		return;

	const assets::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( node ) ];

	for ( int32_t i = 0; i < item.count; i++ )
		assets_kv3_collect ( assets_kv3.links [ static_cast < size_t > ( item.first + i ) ], depth + 1, i );

}

void vpk::browser::assets_kv3_refresh ( ) {

	assets_kv3_rows.clear ( );
	assets_kv3_depths.clear ( );
	assets_kv3_slots.clear ( );
	assets_kv3_flat.clear ( );
	assets_kv3_lines.clear ( );

	if ( !assets_kv3_ready || assets_kv3.nodes.empty ( ) )
		return;

	const assets::kv3_node& root = assets_kv3.nodes [ 0 ];

	for ( int32_t i = 0; i < root.count; i++ )
		assets_kv3_collect ( assets_kv3.links [ static_cast < size_t > ( root.first + i ) ], 0, i );

	assets::format_kv3 ( assets_kv3, 0, 0, assets_kv3_flat, assets_kv3_text_limit );
	assets_kv3_lines.push ( 0 );

	for ( int32_t i = 0; i < assets_kv3_flat.count ( ); i++ ) {

		if ( assets_kv3_flat [ static_cast < size_t > ( i ) ] == L'\n' ) {

			assets_kv3_flat [ static_cast < size_t > ( i ) ] = 0;

			if ( i + 1 < assets_kv3_flat.count ( ) )
				assets_kv3_lines.push ( i + 1 );

		}

	}

	assets_kv3_flat.push ( 0 );

}

void vpk::browser::assets_reveal ( int32_t index ) {

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	bool flat = assets_kind >= 0 || assets_filter.length > 0;

	for ( int32_t i = 0; path [ i ] && !flat; i++ ) {

		if ( path [ i ] != L'/' )
			continue;

		base::writer folder;
		bool open = false;

		for ( int32_t k = 0; k < i; k++ )
			folder.add ( path [ k ] );

		for ( const base::text& item : assets_open_folders )
			open = open || base::same_text ( item.get ( ), folder.text ( ) );

		if ( !open )
			assets_open_folders.push ( base::text ( folder.text ( ) ) );

	}

	assets_refilter ( );

	for ( int32_t r = 0; r < assets_rows.count ( ); r++ ) {

		if ( assets_rows [ static_cast < size_t > ( r ) ].entry == index ) {

			assets_scroll.target = static_cast < float > ( base::max ( r - assets_reveal_margin, 0 ) );

			break;

		}

	}

}

void vpk::browser::assets_open_reference ( const wchar_t* name ) {

	int32_t found = assets_find_entry ( base::writer ( ).add ( name ).add ( L"_c" ).text ( ) );

	if ( found < 0 )
		found = assets_find_entry ( name );

	if ( found < 0 ) {

		assets_note.set ( L"That file is not in this archive." );

		return;

	}

	int32_t keep = assets_inspect;

	assets_reveal ( found );
	assets_select ( found );
	assets_inspect = keep == 3 ? 3 : assets_inspect;

}

void vpk::browser::assets_users_step ( ) {

	if ( assets_users_at < 0 || assets_users_for < 0 || assets_users_for >= assets_archive.entries.count ( ) )
		return;

	base::writer wanted;
	const wchar_t* own = assets_archive.entries [ static_cast < size_t > ( assets_users_for ) ].path.get ( );
	int32_t own_length = base::text_length ( own ) - ( assets::ends_with_folded ( own, L"_c" ) ? 2 : 0 );

	for ( int32_t i = 0; i < own_length; i++ )
		wanted.add ( own [ i ] );

	int32_t stop = base::min ( assets_users_at + assets_users_batch, assets_archive.entries.count ( ) );

	for ( int32_t i = assets_users_at; i < stop; i++ ) {

		const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( i ) ];

		if ( i == assets_users_for || !assets::ends_with_folded ( entry.path.get ( ), L"_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::resource_info info;

		if ( !assets::extract_asset ( assets_archive, i, bytes ) || !assets::read_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
			continue;

		for ( const assets::resource_reference& reference : info.references ) {

			if ( !base::compare_folded ( reference.name.get ( ), wanted.text ( ) ) ) {

				assets_users.push ( i );

				break;

			}

		}

	}

	assets_users_at = stop >= assets_archive.entries.count ( ) ? -1 : stop;
	redraw ( 2 );

}