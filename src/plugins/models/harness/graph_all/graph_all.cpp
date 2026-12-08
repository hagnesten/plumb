#ifdef PLUMB_HARNESS

#include "plugins/models/harness/graph_all/graph_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void harness::graph_ids ( const assets::nm_graph& graph, base::list < base::text >& out ) {

	out.clear ( );

	const wchar_t* keys [ 3 ] = { L"m_comparisionIDs", L"m_optionIDs", L"m_IDs" };

	for ( const assets::nm_graph_node& node : graph.nodes ) {

		for ( const wchar_t* key : keys ) {

			int32_t list = assets::tree_child ( graph.tree, node.item, key );

			for ( int32_t k = 0; list >= 0 && k < graph.tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

				const wchar_t* id = graph.tree.items [ static_cast < size_t > ( graph.tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ].text.get ( );
				bool known = false;

				for ( const base::text& have : out )
					known = known || base::same_text ( have.get ( ), id );

				if ( !known && id && *id )
					out.push ( base::text ( id ) );

			}

		}

	}

}

bool harness::model_graph_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--graph-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t graphs = 0;
	int32_t loaded = 0;
	int32_t links_ok = 0;
	int32_t reached = 0;
	int32_t clips_found = 0;
	int64_t nodes_total = 0;
	int64_t distinct_total = 0;
	int32_t referenced_total = 0;
	int32_t referenced_loaded = 0;
	int32_t listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"graphs", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto exists = [ & ] ( const wchar_t* path ) {

		base::writer wanted;

		wanted.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

		for ( const assets::asset_entry& entry : archive.entries )
			if ( !base::compare_folded ( entry.path.get ( ), wanted.text ( ) ) )
				return true;

		return false;

	};

	auto load_graph = [ & ] ( const wchar_t* path, assets::nm_graph& out ) {

		base::writer wanted;

		wanted.add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" );

		for ( int32_t k = 0; k < archive.entries.count ( ); k++ ) {

			base::list < uint8_t > bytes;

			if ( !base::compare_folded ( archive.entries [ static_cast < size_t > ( k ) ].path.get ( ), wanted.text ( ) ) )
				return assets::extract_asset ( archive, k, bytes ) && assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out );

		}

		return false;

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmgraph_c" ) )
			continue;

		graphs++;

		base::list < uint8_t > bytes;
		assets::nm_graph graph;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), graph ) ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL load " ).add ( entry.path.get ( ) ) );

			continue;

		}

		loaded++;
		nodes_total += graph.nodes.count ( );

		bool links = true;

		for ( const assets::nm_graph_node& node : graph.nodes ) {

			for ( int32_t link : node.links )
				links = links && link >= 0 && link < graph.nodes.count ( );

			links = links && node.data_slot < graph.resources.count ( );

		}

		links_ok += links ? 1 : 0;

		if ( !links && listed++ < 30 )
			append ( report, base::writer ( ).add ( L"FAIL links " ).add ( entry.path.get ( ) ) );

		assets::nm_graph_values values;
		base::list < int32_t > active;
		base::list < assets::nm_graph > children;

		for ( int32_t slot : graph.referenced_slots ) {

			assets::nm_graph& child = children.emplace ( );

			referenced_total++;

			const wchar_t* child_path = slot >= 0 && slot < graph.resources.count ( ) ? graph.resources [ static_cast < size_t > ( slot ) ].get ( ) : nullptr;

			if ( child_path && load_graph ( child_path, child ) )
				referenced_loaded++;
			else {

				child = assets::nm_graph ( );
				append ( report, base::writer ( ).add ( L"referenced graph not loaded " ).add ( entry.path.get ( ) ).add ( L" " ).add ( child_path ? child_path : L"(no slot)" ) );

			}

		}

		assets::default_graph_values ( graph, values );
		values.referenced = &children;

		int32_t clip = assets::evaluate_nm_graph ( graph, values, active );
		const wchar_t* clip_path = assets::graph_clip_path ( graph, values, clip );

		if ( clip >= 0 )
			reached++;

		if ( clip_path && exists ( clip_path ) )
			clips_found++;
		else if ( listed++ < 30 )
			append ( report, base::writer ( ).add ( L"no default clip " ).add ( entry.path.get ( ) ).add ( L" " ).add ( clip_path ? clip_path : L"" ).add ( L" stops at " ).add ( active.empty ( ) ? L"(nothing)" : graph.nodes [ static_cast < size_t > ( active [ static_cast < size_t > ( active.count ( ) - 1 ) ] ) ].kind.get ( ) ).add ( L" after " ).number ( active.count ( ) ).add ( L" nodes" ) );

		base::list < base::text > ids;
		base::list < base::text > child_ids;
		base::list < base::text > distinct;

		auto remember = [ & ] ( const wchar_t* path ) {

			if ( !path )
				return;

			for ( const base::text& have : distinct )
				if ( base::same_text ( have.get ( ), path ) )
					return;

			distinct.push ( base::text ( path ) );

		};

		graph_ids ( graph, ids );

		for ( const assets::nm_graph& child : children ) {

			graph_ids ( child, child_ids );

			for ( const base::text& id : child_ids )
				ids.push ( id );

		}

		remember ( clip_path );

		for ( int32_t flags = 0; flags < 2; flags++ ) {

			for ( const base::text& id : ids ) {

				for ( int32_t p = 0; p < graph.parameters.count ( ); p++ ) {

					if ( base::contains_folded ( graph.parameter_kinds [ static_cast < size_t > ( p ) ].get ( ), L"ControlParameterID" ) )
						values.text [ static_cast < size_t > ( p ) ] = id;

					if ( base::contains_folded ( graph.parameter_kinds [ static_cast < size_t > ( p ) ].get ( ), L"ControlParameterBool" ) )
						values.numbers [ static_cast < size_t > ( p ) ] = static_cast < double > ( flags );

				}

				remember ( assets::graph_clip_path ( graph, values, assets::evaluate_nm_graph ( graph, values, active ) ) );

			}

		}

		distinct_total += distinct.count ( );

	}

	append ( report, base::writer ( ).add ( L"graphs " ).number ( graphs ).add ( L" loaded " ).number ( loaded ).add ( L" nodes " ).number ( nodes_total ).add ( L" with every link and data slot in range " ).number ( links_ok ).add ( L" reaching a clip with default parameters " ).number ( reached ).add ( L" whose clip is in the archive " ).number ( clips_found ).add ( L" distinct clips reached by driving ID parameters " ).number ( distinct_total ).add ( L" referenced graphs " ).number ( referenced_total ).add ( L" loaded and evaluated " ).number ( referenced_loaded ) );
	write_text ( out_path, report );

	return true;

}

#endif