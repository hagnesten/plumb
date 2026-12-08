#include "plugins/models/tools/panes/panes.h"
#include "plugins/models/tools/graph/graph.h"
#include "plugins/models/views/inspector/inspector.h"
#include "plugins/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

bool models::editor::model_headless ( ) const {

	return owner && ( owner->argument ( L"--capture" ) || owner->argument ( L"--self-test" ) || owner->argument ( L"--script-file" ) || owner->argument ( L"--mcp" ) );

}

bool models::editor::model_layout_file ( base::writer& out ) const {

	wchar_t folder [ layout_path_room ] = { };

	if ( model_headless ( ) || !platform::settings_folder ( folder, layout_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\model-layout.txt" );
	disk::native_path ( path.text ( ), out );

	return true;

}

void models::editor::model_layout_setup ( ) {

	if ( model_dock.count > 0 )
		return;

	layout::pane_spec specs [ pane_count ];

	specs [ pane_outliner ] = { "outliner", L"Outliner", layout::edge::LEFT, 0, outliner_width, 200.0f, metric::field + 8.0f, 260.0f, 140.0f };
	specs [ pane_inspector ] = { "inspector", L"Inspector", layout::edge::RIGHT, 0, inspector_width, 240.0f, metric::field + 8.0f, 420.0f, 200.0f };
	specs [ pane_history ] = { "history", L"History", layout::edge::RIGHT, 0, inspector_width, 240.0f, metric::field + 8.0f, 180.0f, 100.0f };
	specs [ pane_graph ] = { "graph", L"Animation graph", layout::edge::BOTTOM, 0, graph_pane_height, 140.0f, metric::field + 6.0f, 420.0f, 320.0f };

	model_dock.name = "model_dock";
	model_dock.center_width = pane_center_width;
	model_dock.center_height = pane_center_height;

	for ( int32_t i = 0; i < pane_count; i++ )
		model_panes [ i ] = layout::add_pane ( model_dock, specs [ i ] );

	base::writer path;
	base::list < char > text;

	if ( model_layout_file ( path ) && files::read_limited ( path.text ( ), text, layout::file_room ) && text.count ( ) > 1 )
		layout::read ( model_dock, text.data ( ) );

	model_dock.changed = false;

}

void models::editor::model_layout_save ( ) {

	if ( !model_dock.changed || mouse_down || model_dock.dragging >= 0 )
		return;

	model_dock.changed = false;

	base::writer path;
	base::writer body;
	base::list < uint8_t > bytes;

	if ( !model_layout_file ( path ) )
		return;

	layout::write ( model_dock, body );

	for ( const wchar_t* at = body.text ( ); *at; at++ )
		bytes.push ( static_cast < uint8_t > ( *at ) );

	disk::write_bytes ( path.text ( ), bytes );

}