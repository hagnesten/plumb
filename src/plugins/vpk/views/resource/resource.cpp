#include "plugins/vpk/views/resource/resource.h"
#include "plugins/vpk/views/browser/browser.h"
#include "ui/style/icons/icons.h"
#include "base/strings/strings.h"

void vpk::browser::draw_assets_inspector ( math::rect body, bool viewer ) {

	if ( assets_inspect == 1 )
		draw_inspect_blocks ( body );
	else if ( assets_inspect == 2 )
		draw_inspect_data ( body );
	else if ( assets_inspect == 3 )
		draw_inspect_references ( body );
	else if ( assets_inspect == 4 || !viewer )
		draw_inspect_hex ( body );

}

void vpk::browser::draw_inspect_blocks ( math::rect body ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect heads ( body.x, body.y, body.w, row_h + 4.0f );
	math::rect list ( body.x, heads.bottom ( ), body.w, body.bottom ( ) - heads.bottom ( ) );
	float x_name = list.x + 12.0f;
	float x_offset = x_name + adv * 7.0f;
	float x_size = x_offset + adv * 12.0f;
	float x_kind = x_size + adv * 12.0f;

	c.fill ( heads, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( heads.x, heads.bottom ( ) - 1.0f, heads.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( L"Block", render::font::SMALL, math::vec2 ( x_name, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Offset", render::font::SMALL, math::vec2 ( x_offset, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Size", render::font::SMALL, math::vec2 ( x_size, heads.center ( ).y ), ink ( tone::INK_FAINT ) );
	c.text ( L"Contents", render::font::SMALL, math::vec2 ( x_kind, heads.center ( ).y ), ink ( tone::INK_FAINT ) );

	int32_t total = assets_resource.blocks.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "inspect_blocks", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 0 ) {

		assets_pick_block ( picked );
		assets_inspect = assets_kv3_ready ? 2 : 4;

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		const assets::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( first + k ) ];
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );
		int32_t version = assets::kv3_version ( assets_bytes.data ( ) + block.offset, block.size );
		base::writer kind;
		wchar_t name [ 5 ] = { };

		for ( int32_t i = 0; i < 4; i++ )
			name [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ i ] ) );

		if ( first + k == assets_block )
			c.fill ( line, 0.0f, ink ( tone::SELECT ) );
		else if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		kind.add ( assets::block_description ( block ) );

		if ( version == assets::kv3_version_legacy )
			kind.add ( L", KeyValues3 legacy" );
		else if ( version )
			kind.add ( L", KeyValues3 v" ).number ( version );

		c.text ( name, render::font::MONO, math::vec2 ( x_name, cy ), ink ( tone::FUNCTION ) );
		c.text ( base::writer ( ).hex ( block.offset, 8 ).text ( ), render::font::MONO, math::vec2 ( x_offset, cy ), ink ( tone::ADDRESS ) );
		c.text ( base::writer ( ).bytes ( block.size ).text ( ), render::font::SMALL, math::vec2 ( x_size, cy ), ink ( tone::INK_SOFT ) );
		c.text ( kind.text ( ), render::font::SMALL, math::vec2 ( x_kind, cy ), version ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ), render::align::LEFT, list.right ( ) - x_kind - 12.0f );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_blocks_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void vpk::browser::draw_inspect_data ( math::rect body ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect list ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float x = bar.x + 10.0f;

	c.fill ( bar, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < assets_resource.blocks.count ( ); i++ ) {

		const assets::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];
		wchar_t name [ 5 ] = { };

		if ( !assets::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), block ) )
			continue;

		for ( int32_t k = 0; k < 4; k++ )
			name [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ k ] ) );

		float w = chip_width ( name );

		if ( x + w > bar.right ( ) - assets_tool_button - 16.0f )
			break;

		if ( gauge_chip ( make_id ( "inspect_data_block", i ), math::rect ( x, bar.y + 6.0f, w, chip_h ), name, assets_block == i, true ) && assets_block != i )
			assets_pick_block ( i );

		x += w + 2.0f;

	}

	math::vec2 toggle_at ( bar.right ( ) - 10.0f - assets_tool_button * 0.5f, bar.center ( ).y );

	if ( assets_kv3_text )
		c.fill ( math::rect ( toggle_at.x - assets_tool_button * 0.5f, toggle_at.y - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "inspect_text_toggle" ), toggle_at, assets_tool_button, icons::FORM, 12.0f, assets_kv3_text ? L"Show as tree" : L"Show as text" ) ) {

		assets_kv3_text = !assets_kv3_text;
		assets_inspect_scroll = scroller ( );

	}

	if ( !assets_kv3_ready ) {

		c.text ( L"This block is not KeyValues3. Open it in the hex view.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 16.0f ), ink ( tone::INK_FAINT ) );

		return;

	}

	int32_t total = assets_kv3_text ? assets_kv3_lines.count ( ) : assets_kv3_rows.count ( );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "inspect_data", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 0 && !assets_kv3_text ) {

		int32_t node = assets_kv3_rows [ static_cast < size_t > ( picked ) ];

		if ( assets_kv3.nodes [ static_cast < size_t > ( node ) ].count > 0 ) {

			assets_kv3_closed [ static_cast < size_t > ( node ) ] = assets_kv3_closed [ static_cast < size_t > ( node ) ] ? 0 : 1;
			assets_kv3_refresh ( );
			total = assets_kv3_rows.count ( );

		}

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );

		if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		if ( assets_kv3_text ) {

			c.text ( assets_kv3_flat.data ( ) + assets_kv3_lines [ static_cast < size_t > ( first + k ) ], render::font::MONO, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::INK ), render::align::LEFT, list.w - 24.0f );

			continue;

		}

		int32_t node = assets_kv3_rows [ static_cast < size_t > ( first + k ) ];
		int32_t depth = assets_kv3_depths [ static_cast < size_t > ( first + k ) ];
		const assets::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( node ) ];
		float indent = list.x + 12.0f + inspect_tree_indent * static_cast < float > ( depth );
		float tx = indent + 14.0f;
		base::writer value;
		tone value_tone = tone::INK;

		for ( int32_t d = 0; d < depth; d++ )
			c.fill ( math::rect ( math::floor ( list.x + 12.0f + inspect_tree_indent * static_cast < float > ( d ) + 5.0f ), ry, 1.0f, row_h ), 0.0f, ink ( tone::LINE ) );

		if ( item.count > 0 )
			c.icon ( assets_kv3_closed [ static_cast < size_t > ( node ) ] ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( indent + 5.0f, cy ), 9.0f, ink ( tone::INK_FAINT ) );

		if ( item.key >= 0 ) {

			float key_w = c.text ( assets::kv3_key ( assets_kv3, node ), render::font::MONO, math::vec2 ( tx, cy ), ink ( tone::NAME ), render::align::LEFT, list.right ( ) - tx - 12.0f );

			tx += key_w;
			tx += c.text ( L" = ", render::font::MONO, math::vec2 ( tx, cy ), ink ( tone::INK_FAINT ) );

		} else {

			float index_w = c.text ( base::writer ( ).add ( L"[" ).number ( assets_kv3_slots [ static_cast < size_t > ( first + k ) ] ).add ( L"]" ).text ( ), render::font::MONO, math::vec2 ( tx, cy ), ink ( tone::INK_FAINT ) );

			tx += index_w + 6.0f;

		}

		assets::kv3_value_text ( assets_kv3, node, value );

		if ( item.kind == assets::kv3_kind::STRING )
			value_tone = tone::STRING;
		else if ( item.kind == assets::kv3_kind::INTEGER || item.kind == assets::kv3_kind::REAL )
			value_tone = tone::NUMBER;
		else if ( item.kind == assets::kv3_kind::BOOLEAN )
			value_tone = tone::KEYWORD;
		else if ( item.kind == assets::kv3_kind::OBJECT || item.kind == assets::kv3_kind::ARRAY || item.kind == assets::kv3_kind::NONE || item.kind == assets::kv3_kind::BLOB )
			value_tone = tone::INK_FAINT;

		c.text ( value.text ( ), render::font::MONO, math::vec2 ( tx, cy ), ink ( value_tone ), render::align::LEFT, base::max ( list.right ( ) - tx - 12.0f, 10.0f ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_data_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void vpk::browser::draw_inspect_references ( math::rect body ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect list ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	bool scanning = assets_users_at >= 0;

	if ( scanning )
		assets_users_step ( );

	c.fill ( bar, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	base::writer status;

	status.number ( assets_resource.references.count ( ) ).add ( assets_resource.references.count ( ) == 1 ? L" file used" : L" files used" );

	if ( assets_users_for == assets_pick ) {

		status.add ( L", used by " ).number ( assets_users.count ( ) );

		if ( scanning )
			status.add ( L" (searching " ).number ( assets_users_at * 100 / base::max ( assets_archive.entries.count ( ), 1 ) ).add ( L"%)" );

	}

	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( icon_button ( make_id ( "inspect_used_by" ), math::vec2 ( bar.right ( ) - 10.0f - assets_tool_button * 0.5f, bar.center ( ).y ), assets_tool_button, icons::SEARCH, 12.0f, L"Find files that use this one" ) && !scanning ) {

		assets_users.clear ( );
		assets_users_for = assets_pick;
		assets_users_at = 0;

	}

	int32_t refs = assets_resource.references.count ( );
	bool show_users = assets_users_for == assets_pick && ( !assets_users.empty ( ) || scanning || assets_users_at < 0 );
	int32_t total = refs + ( show_users ? 1 + assets_users.count ( ) : 0 );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;
	int32_t picked = gauge_list ( "inspect_refs", list, assets_inspect_scroll, total, first, shift, doubled );

	if ( picked >= 0 && picked < refs )
		assets_open_reference ( assets_resource.references [ static_cast < size_t > ( picked ) ].name.get ( ) );
	else if ( picked > refs && picked - refs - 1 < assets_users.count ( ) ) {

		int32_t target = assets_users [ static_cast < size_t > ( picked - refs - 1 ) ];

		assets_reveal ( target );
		assets_select ( target );
		assets_inspect = 3;

		return;

	}

	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		int32_t row = first + k;
		float ry = list.y + static_cast < float > ( k ) * row_h - shift;
		float cy = ry + row_h * 0.5f;
		math::rect line ( list.x, ry, list.w, row_h );

		if ( row == refs ) {

			c.text ( L"Used by", render::font::SMALL_STRONG, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::INK_SOFT ) );

			continue;

		}

		if ( line.contains ( mouse ) && list.contains ( mouse ) )
			c.fill ( line, 0.0f, ink ( tone::HOVER ) );

		const wchar_t* name = row < refs ? assets_resource.references [ static_cast < size_t > ( row ) ].name.get ( ) : assets_archive.entries [ static_cast < size_t > ( assets_users [ static_cast < size_t > ( row - refs - 1 ) ] ) ].path.get ( );

		c.icon ( row < refs ? icons::LINK : icons::BACK, math::vec2 ( list.x + 20.0f, cy ), 11.0f, ink ( tone::INK_FAINT ) );
		c.text ( name, render::font::MONO, math::vec2 ( list.x + 34.0f, cy ), ink ( tone::FUNCTION ), render::align::LEFT, list.w - 46.0f );

	}

	if ( !total )
		c.text ( L"This file does not reference any other file.", render::font::SMALL, math::vec2 ( list.x + 14.0f, list.y + 16.0f ), ink ( tone::INK_FAINT ) );

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_refs_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}

void vpk::browser::draw_inspect_hex ( math::rect body ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	float adv = c.measure ( L"0000000000", render::font::MONO ) * 0.1f;
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect list ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float x = bar.x + 10.0f;
	uint64_t from = 0;
	uint64_t length = static_cast < uint64_t > ( assets_bytes.count ( ) );

	c.fill ( bar, 0.0f, ink ( tone::BASE ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	float whole_w = chip_width ( L"Whole file" );

	if ( gauge_chip ( make_id ( "inspect_hex_whole" ), math::rect ( x, bar.y + 6.0f, whole_w, chip_h ), L"Whole file", assets_block < 0, true ) ) {

		assets_block = -1;
		assets_inspect_scroll = scroller ( );

	}

	x += whole_w + 2.0f;

	for ( int32_t i = 0; assets_is_resource && i < assets_resource.blocks.count ( ); i++ ) {

		const assets::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];
		wchar_t name [ 5 ] = { };

		for ( int32_t k = 0; k < 4; k++ )
			name [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( block.name [ k ] ) );

		float w = chip_width ( name );

		if ( x + w > bar.right ( ) - 10.0f )
			break;

		if ( gauge_chip ( make_id ( "inspect_hex_block", i ), math::rect ( x, bar.y + 6.0f, w, chip_h ), name, assets_block == i, true ) && assets_block != i )
			assets_pick_block ( i );

		x += w + 2.0f;

	}

	if ( assets_block >= 0 && assets_block < assets_resource.blocks.count ( ) ) {

		from = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ].offset;
		length = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ].size;

	}

	int32_t total = static_cast < int32_t > ( ( length + inspect_hex_row - 1 ) / inspect_hex_row );
	int32_t first = 0;
	float shift = 0.0f;
	bool doubled = false;

	gauge_list ( "inspect_hex", list, assets_inspect_scroll, total, first, shift, doubled );
	c.push_clip ( list );

	for ( int32_t k = 0; k < static_cast < int32_t > ( list.h / row_h ) + 2 && first + k < total; k++ ) {

		uint64_t row_at = static_cast < uint64_t > ( first + k ) * inspect_hex_row;
		float cy = list.y + static_cast < float > ( k ) * row_h - shift + row_h * 0.5f;
		base::writer hex;
		base::writer text;

		for ( uint64_t i = 0; i < inspect_hex_row && row_at + i < length; i++ ) {

			uint8_t b = assets_bytes [ static_cast < size_t > ( from + row_at + i ) ];

			hex.hex ( b, 2 ).add ( i == 7 ? L"  " : L" " );
			text.add ( b >= 32 && b < 127 ? static_cast < wchar_t > ( b ) : L'.' );

		}

		c.text ( base::writer ( ).hex ( from + row_at, 8 ).text ( ), render::font::MONO, math::vec2 ( list.x + 12.0f, cy ), ink ( tone::ADDRESS ) );
		c.text ( hex.text ( ), render::font::MONO, math::vec2 ( list.x + 12.0f + adv * 10.0f, cy ), ink ( tone::INK ) );
		c.text ( text.text ( ), render::font::MONO, math::vec2 ( list.x + 12.0f + adv * ( 11.0f + 3.0f * inspect_hex_row + 1.0f ), cy ), ink ( tone::INK_SOFT ) );

	}

	c.pop_clip ( );
	draw_scrollbar ( make_id ( "inspect_hex_bar" ), list, assets_inspect_scroll, static_cast < float > ( total ) + 1.0f, list.h / row_h );

}