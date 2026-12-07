#include "plugins/vpk/tools/tabs/tabs.h"
#include "ui/style/icons/icons.h"
#include "plugins/vpk/views/browser/browser.h"
#include "base/strings/strings.h"

void vpk::browser::assets_stash_tab ( ) {

	if ( assets_tab < 0 || assets_tab >= assets_tabs.count ( ) )
		return;

	archive_tab& tab = assets_tabs [ static_cast < size_t > ( assets_tab ) ];

	tab.archive = base::move ( assets_archive );
	tab.path = assets_open_path;
	tab.order = base::move ( assets_order );
	tab.open_folders = base::move ( assets_open_folders );
	tab.status = base::move ( assets_status );
	tab.pick = assets_pick;
	tab.scroll = assets_scroll;
	assets_archive = assets::asset_archive ( );
	assets_order.clear ( );
	assets_open_folders.clear ( );
	assets_status.clear ( );
	assets_verify_at = -1;
	assets_verify_chunk = -1;

}

void vpk::browser::assets_restore_tab ( int32_t index ) {

	assets_tab = index;

	if ( index < 0 || index >= assets_tabs.count ( ) ) {

		assets_tab = -1;
		assets_open_path.set ( L"" );
		assets_rows.clear ( );
		assets_shown.clear ( );
		assets_select ( -1 );
		assets_pick = -1;

		return;

	}

	archive_tab& tab = assets_tabs [ static_cast < size_t > ( index ) ];

	assets_archive = base::move ( tab.archive );
	assets_open_path = tab.path;
	assets_catalog = assets::item_catalog ( );
	assets_catalog_tried = false;
	assets_order = base::move ( tab.order );
	assets_open_folders = base::move ( tab.open_folders );
	assets_status = base::move ( tab.status );
	assets_scroll = tab.scroll;
	tab.archive = assets::asset_archive ( );
	set_field_text ( assets_path, assets_open_path.get ( ) );
	assets_refilter ( );
	assets_previewed = -2;
	assets_select ( tab.pick );

	if ( tab.pick < 0 )
		assets_pick = -1;

}

void vpk::browser::assets_switch_tab ( int32_t index ) {

	if ( index == assets_tab || index < 0 || index >= assets_tabs.count ( ) )
		return;

	assets_stash_tab ( );
	assets_restore_tab ( index );

}

void vpk::browser::assets_close_tab ( int32_t index ) {

	if ( index < 0 || index >= assets_tabs.count ( ) )
		return;

	if ( index == assets_tab ) {

		assets::release_archive ( assets_archive );
		assets_archive = assets::asset_archive ( );
		assets_tabs.remove_at ( static_cast < size_t > ( index ) );
		assets_tab = -1;
		assets_restore_tab ( assets_tabs.empty ( ) ? -1 : base::min ( index, assets_tabs.count ( ) - 1 ) );

		return;

	}

	assets::release_archive ( assets_tabs [ static_cast < size_t > ( index ) ].archive );
	assets_tabs.remove_at ( static_cast < size_t > ( index ) );

	if ( index < assets_tab )
		assets_tab--;

}

void vpk::browser::draw_assets_tabs ( math::rect area ) {

	plugin::painter& c = paint ( );
	float x = area.x + 6.0f;
	int32_t close = -1;
	int32_t pick = -1;

	c.fill ( area, 0.0f, ink ( tone::TITLE ) );
	c.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < assets_tabs.count ( ); i++ ) {

		const wchar_t* path = i == assets_tab ? assets_open_path.get ( ) : assets_tabs [ static_cast < size_t > ( i ) ].path.get ( );
		const wchar_t* leaf = path;

		for ( const wchar_t* at = path; *at; at++ )
			leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

		float w = base::min ( c.measure ( leaf, render::font::SMALL ) + 54.0f, assets_tab_width );
		math::rect tab ( x, area.y + 3.0f, w, area.h - 3.0f );
		uint64_t id = make_id ( "assets_tab", i );
		widget& item = state ( id );
		bool active = i == assets_tab;

		if ( interact ( id, math::rect ( tab.x, tab.y, tab.w - 22.0f, tab.h ), item ) )
			pick = i;

		c.fill ( tab, metric::radius, active ? ink ( tone::BASE ) : ink ( tone::HOVER ).fade ( item.hover * 1.5f ) );

		if ( active )
			c.fill ( math::rect ( tab.x, tab.y, tab.w, 2.0f ), 0.0f, ink ( tone::ACCENT ) );

		c.icon ( icons::PACKAGE, math::vec2 ( tab.x + 14.0f, tab.center ( ).y ), 11.0f, active ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ) );
		c.text ( leaf, render::font::SMALL, math::vec2 ( tab.x + 26.0f, tab.center ( ).y ), active ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, tab.w - 52.0f );

		if ( icon_button ( make_id ( "assets_tab_close", i ), math::vec2 ( tab.right ( ) - 12.0f, tab.center ( ).y ), 18.0f, icons::CANCEL, 8.0f, L"Close archive" ) )
			close = i;

		x += w + 2.0f;

	}

	if ( icon_button ( make_id ( "assets_tab_add" ), math::vec2 ( x + 12.0f, area.center ( ).y + 1.0f ), 22.0f, icons::ADD, 10.0f, L"Open another archive" ) )
		run ( command_open );

	if ( close >= 0 )
		assets_close_tab ( close );
	else if ( pick >= 0 )
		assets_switch_tab ( pick );

}