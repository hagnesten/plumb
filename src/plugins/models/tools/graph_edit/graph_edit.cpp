#include "plugins/models/tools/graph_edit/graph_edit.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

assets::kv3_tree* models::graph_doc_tree ( assets::editable_doc& doc ) {

	int32_t block = assets::editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return nullptr;

	doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	return &doc.blocks [ static_cast < size_t > ( block ) ].tree;

}

bool models::editor::model_graph_reload ( ) {

	base::list < uint8_t > bytes;
	assets::nm_graph loaded;

	if ( !assets::save_editable_doc ( model_graph_doc, bytes ) || !assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) )
		return false;

	model_graph = static_cast < assets::nm_graph&& > ( loaded );
	model_graph_fields_node = -1;
	model_drive_graph ( );
	redraw ( 2 );

	return true;

}

bool models::editor::model_graph_set_field ( int32_t node, const wchar_t* key, const wchar_t* value, base::writer& note ) {

	assets::kv3_tree* tree = model_graph_open ? graph_doc_tree ( model_graph_doc ) : nullptr;

	if ( !tree || node < 0 || node >= model_graph.nodes.count ( ) || !key ) {

		note.add ( L"Open a graph and give a node number and field." );

		return false;

	}

	base::list < assets::graph_field > fields;
	int32_t item = -1;

	assets::graph_node_fields ( *tree, model_graph.nodes [ static_cast < size_t > ( node ) ].item, fields );

	for ( const assets::graph_field& field : fields )
		if ( item < 0 && base::same_text ( field.key.get ( ), key ) )
			item = field.item;

	if ( item < 0 || !assets::set_graph_field ( *tree, item, value ) ) {

		note.add ( L"Node " ).number ( node ).add ( L" has no field " ).add ( key ).add ( L" that takes " ).add ( value ? value : L"" );

		return false;

	}

	model_graph_reload ( );
	note.add ( L"Set " ).add ( key ).add ( L" of node " ).number ( node ).add ( L" to " ).add ( value );

	return true;

}

bool models::editor::model_graph_set_resource ( int32_t index, const wchar_t* path, base::writer& note ) {

	assets::kv3_tree* tree = model_graph_open ? graph_doc_tree ( model_graph_doc ) : nullptr;

	if ( !tree || !assets::set_graph_resource ( *tree, index, path ) ) {

		note.add ( L"No resource " ).number ( index ).add ( L" in the graph." );

		return false;

	}

	model_graph_reload ( );
	note.add ( L"Resource " ).number ( index ).add ( L" is now " ).add ( path );

	return true;

}

bool models::editor::model_save_graph ( const wchar_t* folder, base::writer& note ) {

	base::writer path;
	base::list < uint8_t > bytes;
	base::list < uint8_t > again;
	assets::editable_doc reloaded;
	assets::editable_compare compared;

	if ( !model_graph_open || !model_output_path ( folder, model_graph_path.get ( ), path ) ) {

		note.add ( L"Open a graph and give a folder." );

		return false;

	}

	if ( !assets::save_editable_doc ( model_graph_doc, bytes ) || !disk::write_bytes ( path.text ( ), bytes ) || !disk::read_bytes_from_disk ( path.text ( ), again ) || !assets::load_editable_doc ( again.data ( ), static_cast < uint64_t > ( again.count ( ) ), reloaded ) || !assets::compare_editable_docs ( model_graph_doc, reloaded, compared ) ) {

		note.add ( L"The graph could not be written or does not reload identically." );

		return false;

	}

	note.add ( L"Saved " ).add ( path.text ( ) ).add ( L", reloaded identically" );

	return true;

}