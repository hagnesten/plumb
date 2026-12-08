#ifdef PLUMB_HARNESS

#include "plugins/models/harness/graph_edit_all/graph_edit_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/nm_graph_edit/nm_graph_edit.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_graph_edit_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--graph-edit-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t graphs = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t fields_edited = 0;
	int32_t swapped = 0;
	int32_t reaching = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"graph edit", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmgraph_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::nm_graph before;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before ) )
			continue;

		graphs++;

		int32_t block = assets::editable_doc_block ( doc, "DATA" );
		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
		base::list < int32_t > edited_nodes;
		base::list < base::text > edited_keys;
		base::list < double > edited_values;
		const wchar_t* failure = nullptr;

		for ( int32_t n = 0; n < before.nodes.count ( ); n++ ) {

			base::list < assets::graph_field > fields;

			assets::graph_node_fields ( tree, before.nodes [ static_cast < size_t > ( n ) ].item, fields );

			for ( const assets::graph_field& field : fields ) {

				if ( field.kind != assets::kv3_kind::REAL )
					continue;

				double wanted = tree.items [ static_cast < size_t > ( field.item ) ].real + 0.5;
				base::writer text;

				text.fixed ( wanted, 6 );

				if ( !assets::set_graph_field ( tree, field.item, text.text ( ) ) ) {

					failure = L"a number field refused a number";

					break;

				}

				edited_nodes.push ( n );
				edited_keys.push ( field.key );
				edited_values.push ( tree.items [ static_cast < size_t > ( field.item ) ].real );

				break;

			}

		}

		bool swap = before.resources.count ( ) >= 2;

		if ( swap ) {

			assets::set_graph_resource ( tree, 0, before.resources [ 1 ].get ( ) );
			assets::set_graph_resource ( tree, 1, before.resources [ 0 ].get ( ) );

		}

		doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;
		assets::nm_graph after;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the graph does not reload identically";
		else if ( !failure && ( !assets::load_nm_graph ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after ) || after.nodes.count ( ) != before.nodes.count ( ) ) )
			failure = L"the edited graph does not load";

		for ( int32_t k = 0; !failure && k < edited_nodes.count ( ); k++ ) {

			base::list < assets::graph_field > fields;
			bool found = false;

			assets::graph_node_fields ( after.tree, after.nodes [ static_cast < size_t > ( edited_nodes [ static_cast < size_t > ( k ) ] ) ].item, fields );

			for ( const assets::graph_field& field : fields )
				if ( !found && base::same_text ( field.key.get ( ), edited_keys [ static_cast < size_t > ( k ) ].get ( ) ) )
					found = math::abs ( static_cast < float > ( after.tree.items [ static_cast < size_t > ( field.item ) ].real - edited_values [ static_cast < size_t > ( k ) ] ) ) < 1e-5f;

			if ( !found )
				failure = L"an edited node field did not reload";

		}

		if ( !failure && swap && ( !base::same_text ( after.resources [ 0 ].get ( ), before.resources [ 1 ].get ( ) ) || !base::same_text ( after.resources [ 1 ].get ( ), before.resources [ 0 ].get ( ) ) ) )
			failure = L"the swapped clips did not reload";

		if ( !failure ) {

			assets::nm_graph_values values;
			base::list < int32_t > active;

			assets::default_graph_values ( after, values );
			reaching += assets::evaluate_nm_graph ( after, values, active ) >= 0 ? 1 : 0;
			fields_edited += edited_nodes.count ( );
			swapped += swap ? 1 : 0;
			passed++;

		} else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"graphs " ).number ( graphs ).add ( L" edited (a number field on every node that has one, the first two clips swapped), saved, reloaded identically and read back with every change " ).number ( passed ).add ( L" node fields edited " ).number ( fields_edited ).add ( L" clip swaps " ).number ( swapped ).add ( L" still reaching a clip with default parameters " ).number ( reaching ) );
	write_text ( out_path, report );

	return true;

}

#endif