#include "plugins/particles/views/texture/texture.h"
#include "plugins/particles/views/tree/tree.h"
#include "assets/texture/texture.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

bool particles::editor_texture_field ( const assets::kv3_item& node ) {

	if ( node.kind != assets::kv3_kind::STRING )
		return false;

	return ( node.keyed && base::same_text ( node.key.get ( ), L"m_hTexture" ) ) || ( node.text.get ( ) && base::ends_with_folded ( node.text.get ( ), L".vtex" ) );

}

void particles::editor::editor_texture_filter ( ) {

	int32_t total = archive_count ( );

	if ( editor_texture_query.revision == editor_texture_revision && total == editor_texture_archive )
		return;

	editor_texture_revision = editor_texture_query.revision;
	editor_texture_archive = total;
	editor_texture_rows.clear ( );
	editor_texture_total = 0;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t i = 0; i < total; i++ ) {

			const wchar_t* path = archive_path ( i );

			if ( !base::ends_with_folded ( path, L".vtex_c" ) )
				continue;

			bool particle = base::contains_folded ( path, L"materials/particle" );

			if ( ( pass == 0 ) != particle )
				continue;

			if ( editor_texture_query.length && !base::contains_folded ( path, editor_texture_query.text ) )
				continue;

			editor_texture_total++;

			if ( editor_texture_rows.count ( ) < editor_texture_row_limit )
				editor_texture_rows.push ( i );

		}

	}

}

void particles::editor::editor_preview_texture ( const wchar_t* path ) {

	if ( !path || !*path || !gpu )
		return;

	bool same = base::same_text ( editor_preview_path.get ( ), path );

	if ( same && editor_preview_stamp == gpu->picture_stamp ( ) )
		return;

	if ( !same ) {

		editor_preview_path.set ( path );
		editor_preview_ok = false;
		editor_preview_width = 0;
		editor_preview_height = 0;
		editor_preview_sequences = 0;
		editor_preview_frames = 0;
		editor_preview_bgra.clear ( );

		base::writer compiled;

		compiled.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

		int32_t entry = archive_find ( compiled.text ( ) );
		base::list < uint8_t > bytes;
		assets::vtex_layout layout;

		editor_preview_found = entry >= 0;

		if ( entry >= 0 && archive_extract ( entry, bytes ) && assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) ) {

			assets::texture_sheet sheet;
			assets::texture_image image;
			base::text problem;
			int32_t mip = 0;

			editor_preview_width = assets::vtex_level_width ( layout, 0 );
			editor_preview_height = assets::vtex_level_height ( layout, 0 );

			if ( assets::read_vtex_sheet ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, sheet ) ) {

				editor_preview_sequences = sheet.sequences.count ( );

				for ( const assets::sheet_sequence& sequence : sheet.sequences )
					editor_preview_frames += sequence.frames.count ( );

			}

			while ( mip + 1 < layout.info.mips && ( assets::vtex_level_width ( layout, mip ) > editor_thumb_limit || assets::vtex_level_height ( layout, mip ) > editor_thumb_limit ) )
				mip++;

			if ( assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) ) {

				assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, editor_preview_bgra );
				editor_preview_image_width = image.width;
				editor_preview_image_height = image.height;
				editor_preview_ok = !editor_preview_bgra.empty ( );

			}

		}

	}

	if ( editor_preview_ok )
		gpu->picture_upload ( editor_preview_bgra.data ( ), editor_preview_image_width, editor_preview_image_height );
	else
		gpu->picture_forget ( );

	editor_preview_stamp = gpu->picture_stamp ( );

}

bool particles::editor::draw_editor_texture ( assets::kv3_tree& tree, int32_t item, float left, float right, float& y ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	const wchar_t* current = tree.items [ static_cast < size_t > ( item ) ].text.get ( ) ? tree.items [ static_cast < size_t > ( item ) ].text.get ( ) : L"";
	uint64_t query_id = make_id ( "editor_texture_query" );

	text_field ( query_id, editor_texture_query, math::rect ( left, y, right - left, metric::field ), L"Search textures in the archive", icons::SEARCH, render::font::UI );
	y += metric::field + 6.0f;
	editor_texture_filter ( );

	const wchar_t* shown = current;
	base::writer hovered_path;
	float list_top = y + editor_thumb_size + 10.0f;

	for ( int32_t r = 0; r < editor_texture_rows.count ( ) && r < editor_texture_rows_shown; r++ ) {

		math::rect line ( left - 4.0f, list_top + static_cast < float > ( r ) * row_h, right - left + 8.0f, row_h );

		if ( over ( line ) ) {

			const wchar_t* path = archive_path ( editor_texture_rows [ static_cast < size_t > ( r ) ] );
			int32_t length = base::text_length ( path );

			for ( int32_t k = 0; k + 2 < length; k++ )
				hovered_path.add ( path [ k ] );

			shown = hovered_path.text ( );

		}

	}

	editor_preview_texture ( shown );

	math::rect thumb ( left, y, editor_thumb_size, editor_thumb_size );

	c.fill ( thumb, metric::radius, ink ( tone::SUNKEN ) );

	if ( editor_preview_ok && base::same_text ( editor_preview_path.get ( ), shown ) ) {

		float aspect = editor_preview_image_height > 0 ? static_cast < float > ( editor_preview_image_width ) / static_cast < float > ( editor_preview_image_height ) : 1.0f;
		math::rect fitted = thumb;

		if ( aspect > 1.0f ) {

			fitted.h = thumb.w / aspect;
			fitted.y += ( thumb.h - fitted.h ) * 0.5f;

		} else {

			fitted.w = thumb.h * aspect;
			fitted.x += ( thumb.w - fitted.w ) * 0.5f;

		}

		c.picture ( fitted, math::rect ( 0.0f, 0.0f, 1.0f, 1.0f ), false, ink ( tone::SUNKEN ).r + 0.06f, ink ( tone::SUNKEN ).r );

	} else
		c.icon ( icons::PICTURE, thumb.center ( ), 16.0f, ink ( tone::INK_FAINT ) );

	c.outline ( thumb, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

	float text_x = thumb.right ( ) + 10.0f;
	float text_w = right - text_x;
	base::writer size;
	base::writer frames;

	if ( editor_preview_width > 0 && base::same_text ( editor_preview_path.get ( ), shown ) ) {

		size.number ( editor_preview_width ).add ( L" \x00D7 " ).number ( editor_preview_height );

		if ( editor_preview_sequences > 0 )
			frames.number ( editor_preview_sequences ).add ( editor_preview_sequences == 1 ? L" sequence, " : L" sequences, " ).number ( editor_preview_frames ).add ( editor_preview_frames == 1 ? L" frame" : L" frames" );
		else
			frames.add ( L"No sprite sheet" );

	} else if ( *shown && editor_preview_found && base::same_text ( editor_preview_path.get ( ), shown ) )
		size.add ( L"Its archive part is not on disk" );
	else if ( *shown )
		size.add ( L"Not in the open archive" );
	else
		size.add ( L"No texture set" );

	c.text ( *shown ? editor_leaf ( shown ) : L"", render::font::SMALL_STRONG, math::vec2 ( text_x, y + 10.0f ), ink ( tone::INK ), render::align::LEFT, text_w );
	c.text ( size.text ( ), render::font::SMALL, math::vec2 ( text_x, y + 28.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, text_w );
	c.text ( frames.text ( ), render::font::SMALL, math::vec2 ( text_x, y + 46.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, text_w );
	y = list_top;

	bool changed = false;

	if ( archive_count ( ) == 0 ) {

		c.text ( L"Open a game archive in the VPK Browser to pick textures", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		y += row_h + 6.0f;

		return false;

	}

	for ( int32_t r = 0; r < editor_texture_rows.count ( ) && r < editor_texture_rows_shown; r++ ) {

		int32_t entry = editor_texture_rows [ static_cast < size_t > ( r ) ];
		const wchar_t* path = archive_path ( entry );
		int32_t length = base::text_length ( path );
		math::rect line ( left - 4.0f, y, right - left + 8.0f, row_h );
		uint64_t row_id = make_id ( "editor_texture_row", entry );
		widget& row = state ( row_id );
		base::writer value;

		for ( int32_t k = 0; k + 2 < length; k++ )
			value.add ( path [ k ] );

		bool picked = base::compare_folded ( value.text ( ), current ) == 0;

		if ( interact ( row_id, line, row ) && !picked ) {

			assets::tree_set_string ( tree, item, value.text ( ) );
			editor_texture_open = 0;
			changed = true;

		}

		if ( row.hover > 0.01f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );

		if ( picked )
			c.icon ( icons::CHECK, math::vec2 ( line.x + 10.0f, line.center ( ).y ), 9.0f, ink ( tone::ACCENT ) );

		float leaf_w = c.text ( editor_leaf ( value.text ( ) ), render::font::SMALL, math::vec2 ( left + 16.0f, line.center ( ).y ), picked ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, ( right - left - 16.0f ) * 0.6f );
		base::writer folder;
		const wchar_t* leaf = editor_leaf ( value.text ( ) );

		for ( const wchar_t* at = value.text ( ); at < leaf; at++ )
			folder.add ( *at );

		c.text ( folder.text ( ), render::font::SMALL, math::vec2 ( right, line.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, right - left - 16.0f - leaf_w - 12.0f );

		if ( row.hover > 0.5f )
			tip ( row_id, value.text ( ), line );

		y += row_h;

	}

	base::writer footer;

	if ( editor_texture_total == 0 )
		footer.add ( L"No textures match" );
	else
		footer.add ( L"Showing " ).number ( base::min ( editor_texture_total, editor_texture_rows_shown ) ).add ( L" of " ).number ( editor_texture_total ).add ( editor_texture_query.length ? L" matches" : L" textures, particle folders first" );

	c.text ( footer.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h + 6.0f;

	return changed;

}