#ifdef PLUMB_HARNESS

#include "plugins/models/harness/decimate_all/decimate_all.h"
#include "plugins/models/tools/decimate/decimate.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "assets/normals/normals.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_decimate_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-decimate-all" );
	const wchar_t* out_path = argument ( L"--model-out" );
	const wchar_t* only = argument ( L"--model-filter" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t meshes = 0;
	int32_t decimated = 0;
	int32_t passed = 0;
	int32_t untouched = 0;
	int32_t listed = 0;
	int64_t before = 0;
	int64_t after = 0;
	double worst = 0.0;
	double mean_sum = 0.0;
	base::text worst_path;
	int64_t compacted = 0;
	int64_t normals_checked = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"decimate", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( only && !base::contains_folded ( entry.path.get ( ), only ) ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh original;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), original, problem ) || original.vertices.empty ( ) )
			continue;

		meshes++;

		assets::editable_doc untouched_doc = doc;
		doc_history::doc_step step;
		models::decimate_totals totals;
		const wchar_t* failure = nullptr;

		if ( !models::decimate_doc ( doc, -1, 0.5f, &step, totals ) ) {

			untouched++;

			continue;

		}

		decimated++;

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;
		assets::model_mesh shrunk;
		base::text shrunk_problem;

		if ( totals.after >= totals.before )
			failure = L"no triangle was removed";
		else if ( totals.boundary_after != totals.boundary_before )
			failure = L"the open edges changed, so a hole opened or closed";
		else if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
			failure = L"the model does not reload identically";
		else if ( !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), shrunk, shrunk_problem ) || shrunk.vertices.count ( ) != original.vertices.count ( ) || shrunk.indices.count ( ) != original.indices.count ( ) - totals.compacted * 3 )
			failure = L"the decimated mesh does not load with the same buffers";
		else if ( models::count_live_triangles ( shrunk ) != models::count_live_triangles ( original ) - ( totals.before - totals.after ) )
			failure = L"the drawn triangle count is not what was decimated";

		for ( int32_t k = 0; !failure && k < shrunk.indices.count ( ); k++ )
			if ( shrunk.indices [ static_cast < size_t > ( k ) ] >= static_cast < uint32_t > ( shrunk.vertices.count ( ) ) )
				failure = L"an index points past the vertices";

		for ( int32_t m = 0; !failure && m < assets::embedded_mesh_count ( doc ); m++ ) {

			base::list < assets::topology_call > calls;
			base::list < assets::mesh_vertex_data > vertex_list;

			if ( !assets::read_topology_calls ( doc, m, calls ) || !assets::read_mesh_vertices ( doc, m, vertex_list ) )
				continue;

			for ( const assets::topology_call& call : calls ) {

				const assets::mesh_vertex_data* data = nullptr;
				assets::topology_mesh current;
				base::list < float > geometric;
				bool decimated = false;

				for ( int32_t k = 0; k < totals.changed_meshes.count ( ); k++ )
					decimated = decimated || ( totals.changed_meshes [ static_cast < size_t > ( k ) ] == m && totals.changed_buffers [ static_cast < size_t > ( k ) ] == call.vertex_buffer );

				if ( !decimated )
					continue;

				for ( const assets::mesh_vertex_data& candidate : vertex_list )
					if ( candidate.buffer == call.vertex_buffer )
						data = &candidate;

				if ( !data || data->normal_offset < 0 || call.meshlets || call.morphs || !assets::read_buffer_topology ( doc, m, call.vertex_buffer, current ) )
					continue;

				assets::geometric_normals ( current, geometric );

				for ( int32_t t = 0; t < current.triangles.count ( ) && !failure; t++ ) {

					uint32_t v = current.triangles [ static_cast < size_t > ( t ) ];
					const float* g = geometric.data ( ) + static_cast < size_t > ( v ) * 3;
					float normal [ 3 ] = { };
					float tangent [ 3 ] = { };
					float sign = 1.0f;

					if ( g [ 0 ] * g [ 0 ] + g [ 1 ] * g [ 1 ] + g [ 2 ] * g [ 2 ] < 0.5f || !assets::decode_vertex_normal ( data->bytes.data ( ) + static_cast < size_t > ( v ) * data->stride, data->normal_offset, data->normal_format, normal, tangent, sign ) )
						continue;

					normals_checked++;

					if ( normal [ 0 ] * g [ 0 ] + normal [ 1 ] * g [ 1 ] + normal [ 2 ] * g [ 2 ] < 0.99f )
						failure = L"a decimated vertex keeps a normal that does not match the new surface";

				}

			}

		}

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( untouched_doc, doc, back ) )
				failure = L"the decimation does not undo exactly";

		}

		compacted += totals.compacted;
		before += totals.before;
		after += totals.after;
		if ( totals.max_error > worst ) {

			worst = totals.max_error;
			worst_path = base::text ( entry.path.get ( ) );

		}
		mean_sum += totals.mean_error;

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" open edges " ).number ( totals.boundary_before ).add ( L" to " ).number ( totals.boundary_after ) );

	}

	append ( report, base::writer ( ).add ( L"worst error in " ).add ( worst_path.get ( ) ) );
	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with meshes " ).number ( meshes ).add ( L" decimated to half " ).number ( decimated ).add ( L" with fewer triangles, the same open edges, an identical reload, the right drawn count and an exact undo " ).number ( passed ).add ( L" nothing collapsible (all seams or open edges) " ).number ( untouched ).add ( L" triangles " ).number ( before ).add ( L" to " ).number ( after ).add ( L" removed from the index buffers " ).number ( compacted ).add ( L" recomputed normals checked against the new surface " ).number ( normals_checked ).add ( L" worst error " ).fixed ( worst, 3 ).add ( L" units, average of mean errors " ).fixed ( decimated ? mean_sum / decimated : 0.0, 4 ) );
	write_text ( out_path, report );

	return true;

}

#endif