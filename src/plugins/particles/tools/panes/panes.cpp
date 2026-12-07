#include "plugins/particles/tools/panes/panes.h"
#include "plugins/particles/tools/save/save.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/views/import/import.h"
#include "plugins/particles/tools/autosave/autosave.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

bool particles::editor::editor_layout_file ( base::writer& out ) const {

	wchar_t folder [ autosave_path_room ] = { };

	if ( editor_headless ( ) || !platform::settings_folder ( folder, autosave_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\particle-layout.txt" );
	native_path ( path.text ( ), out );

	return true;

}

void particles::editor::editor_layout_setup ( ) {

	if ( editor_dock.count > 0 )
		return;

	layout::pane_spec specs [ 4 ];

	specs [ pane_tree ] = { "tree", L"Effect tree", layout::edge::LEFT, 0, editor_tree_width, 200.0f, metric::field + 8.0f, 260.0f, 140.0f };
	specs [ pane_inspector ] = { "inspector", L"Inspector", layout::edge::RIGHT, 0, editor_inspector_width, 240.0f, metric::field + 8.0f, 280.0f, 160.0f };
	specs [ pane_timeline ] = { "timeline", L"Timeline", layout::edge::BOTTOM, 0, pane_timeline_size, 96.0f, metric::field + 6.0f, 420.0f, 340.0f };
	specs [ pane_import ] = { "import", L"Game particles", layout::edge::LEFT, 1, editor_import_width, editor_import_min, metric::field + 8.0f, 300.0f, 200.0f };

	editor_dock.name = "particle_dock";
	editor_dock.center_width = pane_center_width;
	editor_dock.center_height = pane_center_height;

	for ( int32_t i = 0; i < 4; i++ )
		editor_panes [ i ] = layout::add_pane ( editor_dock, specs [ i ] );

	base::writer path;
	base::list < char > text;

	if ( editor_layout_file ( path ) && files::read_limited ( path.text ( ), text, layout::file_room ) && text.count ( ) > 1 )
		layout::read ( editor_dock, text.data ( ) );

	editor_dock.changed = false;

}

void particles::editor::editor_layout_save ( ) {

	if ( !editor_dock.changed || mouse_down || editor_dock.dragging >= 0 )
		return;

	editor_dock.changed = false;

	base::writer path;
	base::writer body;
	base::list < uint8_t > bytes;

	if ( !editor_layout_file ( path ) )
		return;

	layout::write ( editor_dock, body );

	for ( const wchar_t* at = body.text ( ); *at; at++ )
		bytes.push ( static_cast < uint8_t > ( *at ) );

	write_bytes ( path.text ( ), bytes );

}