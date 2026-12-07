#include "plugins/particles/views/save/save.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/views/tree/tree.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::editor::draw_editor_save ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;
	float y = area.y + 6.0f;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::EXPORT, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Save", render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "editor_save_close" ), math::vec2 ( right - 8.0f, y + row_h * 0.5f ), 20.0f, icons::CANCEL, 8.0f, L"Close" ) )
		editor_save_open = false;

	y += row_h + 4.0f;
	text_field ( make_id ( "editor_save_folder" ), editor_save_folder_field, math::rect ( left, y, right - left, metric::field ), L"Folder to save into", icons::FOLDER, render::font::UI );
	y += metric::field + 6.0f;

	bool has_folder = editor_save_folder_field.length > 0;
	float half = ( right - left - 6.0f ) * 0.5f;
	float chip_h = metric::field - 4.0f;
	const wchar_t* whole_label = L"Self-contained";
	math::rect whole_chip ( left, y, chip_width ( whole_label ), chip_h );

	if ( gauge_chip ( make_id ( "editor_save_whole" ), whole_chip, whole_label, editor_save_whole, true ) )
		editor_save_whole = !editor_save_whole;

	if ( over ( whole_chip ) )
		tip ( make_id ( "editor_save_whole" ), L"Fork every linked game system first, so the saved folder holds every system the effect needs and no game paths remain", whole_chip );

	c.text ( editor_save_whole ? L"forks linked children before saving" : L"linked children stay game paths", render::font::SMALL, math::vec2 ( whole_chip.right ( ) + 8.0f, whole_chip.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, right - whole_chip.right ( ) - 8.0f );
	y += chip_h + 6.0f;

	if ( button ( make_id ( "editor_save_files" ), math::rect ( left, y, half, 26.0f ), L"Save files", icons::EXPORT, true ) ) {

		if ( !has_folder )
			editor_save_note = base::text ( L"Type the folder to save into first." );
		else {

			if ( editor_save_whole )
				editor_fork_all ( );

			int32_t written = editor_save_folder ( editor_save_folder_field.text );

			editor_save_note = base::text ( written < 0 ? L"Some files could not be written. Check that the folder can be created." : base::writer ( ).add ( L"Saved " ).number ( written ).add ( L" files." ).text ( ) );

		}

	}

	if ( button ( make_id ( "editor_save_vpk" ), math::rect ( left + half + 6.0f, y, half, 26.0f ), L"Save as VPK", icons::PACKAGE, false ) ) {

		if ( !has_folder )
			editor_save_note = base::text ( L"Type the folder to save into first." );
		else {

			base::writer path;

			if ( editor_save_whole )
				editor_fork_all ( );

			path.add ( editor_save_folder_field.text ).add ( L"\\" ).add ( editor_effect.name.get ( ) ).add ( L".vpk" );
			editor_save_note = base::text ( editor_save_vpk ( path.text ( ) ) ? base::writer ( ).add ( L"Saved " ).add ( path.text ( ) ).text ( ) : L"The VPK could not be written." );

		}

	}

	y += 32.0f;

	const wchar_t* exports [ 2 ] = { L"PNG frames", L"MP4 video" };
	uint32_t export_glyphs [ 2 ] = { icons::PICTURE, icons::VIDEO };

	for ( int32_t k = 0; k < 2; k++ ) {

		math::rect place ( left + static_cast < float > ( k ) * ( half + 6.0f ), y, half, 26.0f );
		uint64_t id = make_id ( "editor_export", k );

		if ( button ( id, place, exports [ k ], export_glyphs [ k ], false ) ) {

			if ( !has_folder )
				editor_save_note = base::text ( L"Type the folder to save into first." );
			else {

				base::writer target;

				target.add ( editor_save_folder_field.text ).add ( L"\\" ).add ( editor_effect.name.get ( ) ).add ( k == 0 ? L"_frames" : L".mp4" );
				editor_export_begin ( k, target.text ( ) );

			}

		}

		if ( over ( place ) )
			tip ( id, k == 0 ? L"Render the timeline (or the loop range) to numbered 640\x00D7" L"360 PNG files at 30 frames per second" : L"Render the timeline (or the loop range) to a 640\x00D7" L"360 H.264 MP4 at 30 frames per second, written by Plumb itself", place );

	}

	y += 32.0f;

	if ( !editor_save_note.empty ( ) ) {

		c.text ( editor_save_note.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
		y += row_h;

	}

	math::rect list ( area.x, y, area.w, area.bottom ( ) - y );
	uint64_t scroll_id = make_id ( "editor_save_scroll" );

	scroll_region ( scroll_id, list );
	editor_save_scroll.target = base::max ( editor_save_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_save_scroll.offset += ( editor_save_scroll.target - editor_save_scroll.offset ) * 0.35f;
	c.push_clip ( list );

	float top = y;

	y -= editor_save_scroll.offset;
	c.text ( L"Files", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h;

	for ( const assets::effect_system& item : editor_effect.systems ) {

		base::writer line;

		editor_system_label ( item.path.get ( ), &item == &editor_effect.systems [ 0 ] ? L"" : editor_effect.name.get ( ), line );
		line.add ( item.linked ? L"  (game file, not written)" : L".vpcf, .vpcf_c" );

		if ( !item.linked ) {

			uint64_t id = make_id ( "editor_save_file", static_cast < int64_t > ( &item - editor_effect.systems.data ( ) ) );
			math::rect spot ( left, y, right - left, row_h );

			if ( over ( spot ) )
				tip ( id, item.path.get ( ), spot );

		}
		c.icon ( item.linked ? icons::LINK : icons::DOCUMENT, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_FAINT ) );
		c.text ( line.text ( ), render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), item.linked ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - left - 18.0f );
		y += row_h;

	}

	y += 6.0f;

	if ( editor_change_system != editor_system || editor_change_revision != editor_effect.revision ) {

		editor_change_system = editor_system;
		editor_change_revision = editor_effect.revision;
		editor_changes ( editor_system, editor_change_lines );

	}

	const assets::effect_system& current = editor_effect.systems [ static_cast < size_t > ( editor_system ) ];
	base::writer heading;

	heading.add ( L"Changes in " );
	editor_system_label ( current.path.get ( ), L"", heading );
	c.text ( heading.text ( ), render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h;

	if ( current.compiled.empty ( ) ) {

		c.text ( L"New system, nothing to compare with.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
		y += row_h;

	} else if ( editor_change_lines.empty ( ) ) {

		c.text ( L"Same as the original file.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
		y += row_h;

	}

	for ( const base::text& line : editor_change_lines ) {

		const wchar_t* text = line.get ( );
		tone shade = base::starts_with ( text, base::text_length ( text ), L"added" ) ? tone::SUCCESS : ( base::starts_with ( text, base::text_length ( text ), L"removed" ) ? tone::DANGER : tone::INK );

		y += c.paragraph ( text, render::font::SMALL, math::vec2 ( left, y + 3.0f ), right - left, ink ( shade ) ) + 4.0f;

	}

	c.pop_clip ( );

	float content = y + editor_save_scroll.offset - top + 8.0f;

	editor_save_scroll.target = base::min ( editor_save_scroll.target, base::max ( content - list.h, 0.0f ) );

}